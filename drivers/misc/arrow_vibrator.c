/*
 * Vibrator driver for Nokia Lumia 820 (arrow)
 *
 * M2110 LRA motor is driven by N2180 Class-D amp:
 *   - Enable (_SDL): PM8921 GPIO 20 (VIBRA_AMP_EN)
 *   - Drive signal:  MSM8960 GPIO 54 (VIBRA_CTRL) square wave at LRA resonance
 */

#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/gpio.h>
#include <linux/hrtimer.h>
#include <linux/workqueue.h>
#include <linux/mutex.h>
#include <linux/device.h>
#include <mach/irqs.h>
#include <mach/gpiomux.h>

#include "../staging/android/timed_output.h"

#define PM_VIBRA_EN_GPIO	(NR_GPIO_IRQS + 20 - 1) /* PM8921 GPIO 20 */
#define MSM_VIBRA_CTRL_GPIO	54
#define DEFAULT_FREQ_HZ		175
#define MAX_TIMEOUT_MS		15000

struct arrow_vib {
	struct timed_output_dev tdev;
	struct hrtimer toggle_timer;
	struct hrtimer stop_timer;
	struct work_struct off_work;
	struct mutex lock;
	unsigned long half_period_ns;
	unsigned int freq_hz;
	int pwm_state;
	bool active;
};

static struct arrow_vib arrow_vib_data;

static void arrow_vib_off_work(struct work_struct *work)
{
	struct arrow_vib *vib = container_of(work, struct arrow_vib, off_work);

	mutex_lock(&vib->lock);
	if (!vib->active)
		gpio_set_value_cansleep(PM_VIBRA_EN_GPIO, 0);
	mutex_unlock(&vib->lock);
}

static enum hrtimer_restart arrow_vib_toggle_cb(struct hrtimer *timer)
{
	struct arrow_vib *vib =
		container_of(timer, struct arrow_vib, toggle_timer);

	if (!vib->active)
		return HRTIMER_NORESTART;

	vib->pwm_state = !vib->pwm_state;
	gpio_set_value(MSM_VIBRA_CTRL_GPIO, vib->pwm_state);
	hrtimer_forward_now(timer, ktime_set(0, vib->half_period_ns));
	return HRTIMER_RESTART;
}

static enum hrtimer_restart arrow_vib_stop_cb(struct hrtimer *timer)
{
	struct arrow_vib *vib =
		container_of(timer, struct arrow_vib, stop_timer);

	vib->active = false;
	hrtimer_try_to_cancel(&vib->toggle_timer);
	gpio_set_value(MSM_VIBRA_CTRL_GPIO, 0);
	schedule_work(&vib->off_work);
	return HRTIMER_NORESTART;
}

static void arrow_vib_enable(struct timed_output_dev *tdev, int value)
{
	struct arrow_vib *vib = container_of(tdev, struct arrow_vib, tdev);

	hrtimer_cancel(&vib->stop_timer);
	hrtimer_cancel(&vib->toggle_timer);
	cancel_work_sync(&vib->off_work);

	mutex_lock(&vib->lock);
	if (value <= 0) {
		vib->active = false;
		gpio_set_value(MSM_VIBRA_CTRL_GPIO, 0);
		gpio_set_value_cansleep(PM_VIBRA_EN_GPIO, 0);
	} else {
		if (value > MAX_TIMEOUT_MS)
			value = MAX_TIMEOUT_MS;
		vib->active = true;
		vib->pwm_state = 1;
		gpio_set_value_cansleep(PM_VIBRA_EN_GPIO, 1);
		gpio_set_value(MSM_VIBRA_CTRL_GPIO, 1);
		hrtimer_start(&vib->toggle_timer,
			      ktime_set(0, vib->half_period_ns),
			      HRTIMER_MODE_REL);
		hrtimer_start(&vib->stop_timer,
			      ktime_set(value / 1000,
					(value % 1000) * 1000000),
			      HRTIMER_MODE_REL);
	}
	mutex_unlock(&vib->lock);
}

static int arrow_vib_get_time(struct timed_output_dev *tdev)
{
	struct arrow_vib *vib = container_of(tdev, struct arrow_vib, tdev);

	if (hrtimer_active(&vib->stop_timer)) {
		ktime_t r = hrtimer_get_remaining(&vib->stop_timer);
		return (int)ktime_to_ms(r);
	}
	return 0;
}

static ssize_t freq_hz_show(struct device *dev, struct device_attribute *attr,
			    char *buf)
{
	return snprintf(buf, PAGE_SIZE, "%u\n", arrow_vib_data.freq_hz);
}

static ssize_t freq_hz_store(struct device *dev, struct device_attribute *attr,
			     const char *buf, size_t count)
{
	unsigned int val;

	if (kstrtouint(buf, 10, &val) || val < 50 || val > 500)
		return -EINVAL;

	mutex_lock(&arrow_vib_data.lock);
	arrow_vib_data.freq_hz = val;
	arrow_vib_data.half_period_ns = 500000000UL / val;
	mutex_unlock(&arrow_vib_data.lock);
	return count;
}

static DEVICE_ATTR(freq_hz, S_IRUGO | S_IWUSR, freq_hz_show, freq_hz_store);

static int __init arrow_vibrator_init(void)
{
	int rc;

	rc = gpio_tlmm_config(GPIO_CFG(MSM_VIBRA_CTRL_GPIO, 0,
				       GPIO_CFG_OUTPUT, GPIO_CFG_NO_PULL,
				       GPIO_CFG_2MA), GPIO_CFG_ENABLE);
	if (rc)
		pr_warn("%s: gpio_tlmm_config(54) failed: %d\n", __func__, rc);

	rc = gpio_request_one(MSM_VIBRA_CTRL_GPIO, GPIOF_OUT_INIT_LOW,
			      "vibra_ctrl");
	if (rc) {
		pr_err("%s: gpio_request(54) failed: %d\n", __func__, rc);
		return rc;
	}

	rc = gpio_request_one(PM_VIBRA_EN_GPIO, GPIOF_OUT_INIT_LOW,
			      "vibra_en");
	if (rc) {
		pr_err("%s: gpio_request(PM20) failed: %d\n", __func__, rc);
		gpio_free(MSM_VIBRA_CTRL_GPIO);
		return rc;
	}

	mutex_init(&arrow_vib_data.lock);
	INIT_WORK(&arrow_vib_data.off_work, arrow_vib_off_work);
	hrtimer_init(&arrow_vib_data.toggle_timer, CLOCK_MONOTONIC,
		     HRTIMER_MODE_REL);
	arrow_vib_data.toggle_timer.function = arrow_vib_toggle_cb;
	hrtimer_init(&arrow_vib_data.stop_timer, CLOCK_MONOTONIC,
		     HRTIMER_MODE_REL);
	arrow_vib_data.stop_timer.function = arrow_vib_stop_cb;

	arrow_vib_data.freq_hz = DEFAULT_FREQ_HZ;
	arrow_vib_data.half_period_ns = 500000000UL / DEFAULT_FREQ_HZ;

	arrow_vib_data.tdev.name = "vibrator";
	arrow_vib_data.tdev.enable = arrow_vib_enable;
	arrow_vib_data.tdev.get_time = arrow_vib_get_time;

	rc = timed_output_dev_register(&arrow_vib_data.tdev);
	if (rc) {
		pr_err("%s: timed_output_dev_register failed: %d\n",
		       __func__, rc);
		gpio_free(PM_VIBRA_EN_GPIO);
		gpio_free(MSM_VIBRA_CTRL_GPIO);
		return rc;
	}

	rc = device_create_file(arrow_vib_data.tdev.dev, &dev_attr_freq_hz);
	if (rc)
		pr_warn("%s: failed to create freq_hz attr: %d\n",
			__func__, rc);

	pr_info("arrow_vibrator: registered (EN=PM20, CTRL=GPIO54, %u Hz)\n",
		arrow_vib_data.freq_hz);
	return 0;
}

static void __exit arrow_vibrator_exit(void)
{
	hrtimer_cancel(&arrow_vib_data.stop_timer);
	hrtimer_cancel(&arrow_vib_data.toggle_timer);
	cancel_work_sync(&arrow_vib_data.off_work);
	device_remove_file(arrow_vib_data.tdev.dev, &dev_attr_freq_hz);
	timed_output_dev_unregister(&arrow_vib_data.tdev);
	gpio_set_value(MSM_VIBRA_CTRL_GPIO, 0);
	gpio_set_value_cansleep(PM_VIBRA_EN_GPIO, 0);
	gpio_free(PM_VIBRA_EN_GPIO);
	gpio_free(MSM_VIBRA_CTRL_GPIO);
}

late_initcall(arrow_vibrator_init);
module_exit(arrow_vibrator_exit);

MODULE_DESCRIPTION("Nokia Lumia 820 (arrow) LRA vibrator driver");
MODULE_LICENSE("GPL");
