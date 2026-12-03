/*
 * Copyright (c) 2026 Canonical Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef UI_H_
#define UI_H_

/* What the badge shows. Exactly one page is on the panel at any time. */
enum ui_page {
	UI_PAGE_NAME,   /* name, job title, company */
	UI_PAGE_QR,     /* QR code */
	UI_PAGE_STATUS, /* battery and firmware details */
};

/* Everything a page may print. The strings must stay valid during the call. */
struct ui_content {
	const char *name;
	const char *title;
	const char *company;
	const char *qr_text;
	const char *qr_caption;
	/* Battery voltage in millivolts, or a negative value if unknown. */
	int battery_mv;
	/* One line for the status page, or NULL. */
	const char *note;
};

/*
 * Draw a page and refresh the panel. The call returns when the refresh has
 * finished, which takes a few seconds on ePaper.
 */
void ui_show(enum ui_page page, const struct ui_content *content);

#endif /* UI_H_ */
