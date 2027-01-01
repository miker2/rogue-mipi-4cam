// SPDX-License-Identifier: Apache-2.0
/*
 * fsync_pulse_gen.c
 *
 * Simple bring-up FSYNC1 (P1 pin 85) pulse generator via Linux GPIO v2 chardev.
 * Drives idle-LOW, active-HIGH pulses matching Rev B R31 (10k pull-down) to
 * trigger all 4 cameras (J2..J5 pin 6) + BOTH IMUs (U10 pin 9, J8 pin 7) together.
 *
 * NOTE: For production VIO/SLAM with sub-microsecond jitter, prefer configuring
 * Tegra234's hardware TSC_EDGE_OUT0 (module pin A62 / PBB.00) or Jetson GTE/HTE
 * instead of a userspace timer loop.
 */

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <linux/gpio.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

static volatile sig_atomic_t g_stop = 0;

static void on_sig(int sig)
{
	(void)sig;
	g_stop = 1;
}

static void add_ns(struct timespec *t, long long ns)
{
	t->tv_nsec += (long)(ns % 1000000000LL);
	t->tv_sec  += (time_t)(ns / 1000000000LL);
	if (t->tv_nsec >= 1000000000L) {
		t->tv_nsec -= 1000000000L;
		t->tv_sec  += 1;
	}
}

static int set_line(int line_fd, int high)
{
	struct gpio_v2_line_values v = {
		.bits = high ? 1ULL : 0ULL,
		.mask = 1ULL,
	};
	return ioctl(line_fd, GPIO_V2_LINE_SET_VALUES_IOCTL, &v);
}

int main(int argc, char **argv)
{
	const char *chip = "/dev/gpiochip1";
	uint32_t line = 0;
	double fps = 30.0;
	long pulse_us = 100;
	unsigned long count = 0;

	static const struct option opts[] = {
		{ "chip",     required_argument, NULL, 'c' },
		{ "line",     required_argument, NULL, 'l' },
		{ "fps",      required_argument, NULL, 'f' },
		{ "pulse-us", required_argument, NULL, 'p' },
		{ "count",    required_argument, NULL, 'n' },
		{ NULL, 0, NULL, 0 }
	};
	int opt;
	while ((opt = getopt_long(argc, argv, "c:l:f:p:n:", opts, NULL)) != -1) {
		switch (opt) {
		case 'c': chip = optarg; break;
		case 'l': line = (uint32_t)strtoul(optarg, NULL, 10); break;
		case 'f': fps = strtod(optarg, NULL); break;
		case 'p': pulse_us = strtol(optarg, NULL, 10); break;
		case 'n': count = strtoul(optarg, NULL, 10); break;
		default:
			fprintf(stderr, "Usage: %s --chip /dev/gpiochipX --line N [--fps 30] [--pulse-us 100] [--count 0]\n", argv[0]);
			return 2;
		}
	}
	if (fps <= 0.0 || pulse_us <= 0) {
		fprintf(stderr, "ERROR: fps and pulse-us must be positive\n");
		return 2;
	}

	signal(SIGINT, on_sig);
	signal(SIGTERM, on_sig);

	int cfd = open(chip, O_RDONLY);
	if (cfd < 0) {
		fprintf(stderr, "ERROR: open(%s): %s\n", chip, strerror(errno));
		return 1;
	}
	struct gpio_v2_line_request req;
	memset(&req, 0, sizeof(req));
	req.offsets[0] = line;
	req.num_lines = 1;
	req.config.flags = GPIO_V2_LINE_FLAG_OUTPUT;
	strncpy(req.consumer, "rogue-fsync1-gen", sizeof(req.consumer) - 1);
	if (ioctl(cfd, GPIO_V2_GET_LINE_IOCTL, &req) < 0) {
		fprintf(stderr, "ERROR: GPIO_V2_GET_LINE_IOCTL(%s:%u): %s\n", chip, line, strerror(errno));
		close(cfd);
		return 1;
	}
	close(cfd);

	long long period_ns = (long long)(1e9 / fps);
	long long pulse_ns  = (long long)pulse_us * 1000LL;
	struct timespec next;
	clock_gettime(CLOCK_MONOTONIC, &next);

	unsigned long seq = 0;
	while (!g_stop && (!count || seq < count)) {
		set_line(req.fd, 1);
		struct timespec pw = { .tv_sec = pulse_ns / 1000000000LL, .tv_nsec = (long)(pulse_ns % 1000000000LL) };
		nanosleep(&pw, NULL);
		set_line(req.fd, 0);

		seq++;
		printf("%lu,%lld\n", seq, (long long)next.tv_sec * 1000000000LL + next.tv_nsec);
		fflush(stdout);

		add_ns(&next, period_ns);
		clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL);
	}

	set_line(req.fd, 0);
	close(req.fd);
	return 0;
}
