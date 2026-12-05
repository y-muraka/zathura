/* SPDX-License-Identifier: Zlib */

#ifndef ZATHURA_READING_H
#define ZATHURA_READING_H

#include <stdbool.h>
#include <stddef.h>

#include "visual.h"
#include "zathura.h"

/**
 * A sentence of a page: the indices of its first and last character, which
 * are never blank
 */
typedef struct zathura_reading_span_s {
  size_t first; /**< First character of the sentence */
  size_t last;  /**< Last character of the sentence */
} zathura_reading_span_t;

/**
 * Split the text of a page into sentences.
 *
 * A sentence ends after a full stop, question mark or exclamation mark that
 * is followed by a blank, except after common abbreviations and initials or
 * before a lower case letter. It also ends after 。, ！, ？ and ．, at an
 * empty line, where the distance to the next line is larger than usual and
 * where the size of the text changes.
 *
 * @param text The text of the page
 * @param n Set to the number of sentences
 * @return The sentences in reading order, or NULL if there are none. Free it
 *   with g_free.
 */
zathura_reading_span_t* zathura_reading_sentences(const zathura_visual_text_t* text, size_t* n);

/**
 * Rectangles that cover a range of the text of a page, one per line.
 *
 * @param text The text of the page
 * @param first The first character
 * @param last The last character
 * @return List of zathura_rectangle_t, or NULL on failure
 */
girara_list_t* zathura_reading_rectangles(const zathura_visual_text_t* text, size_t first, size_t last);

/**
 * Highlight the first sentence in view. Does nothing if the reading guide is
 * already shown.
 *
 * @param zathura The zathura session
 * @return true if a sentence is highlighted
 */
bool zathura_reading_start(zathura_t* zathura);

/**
 * Remove the highlight of the reading guide.
 *
 * @param zathura The zathura session
 */
void zathura_reading_stop(zathura_t* zathura);

/**
 * Show or hide the reading guide.
 *
 * @param zathura The zathura session
 */
void zathura_reading_toggle(zathura_t* zathura);

/**
 * Highlight a following or preceding sentence and scroll to it. If the
 * reading guide is hidden, or its sentence is out of view, the first sentence
 * in view is highlighted instead.
 *
 * @param zathura The zathura session
 * @param forward true for following sentences, false for preceding ones
 * @param count Number of sentences to move by
 */
void zathura_reading_move(zathura_t* zathura, bool forward, unsigned int count);

/**
 * Show the reading guide for a document that was just opened, if the setting
 * reading-guide is enabled.
 *
 * @param zathura The zathura session
 */
void zathura_reading_document_opened(zathura_t* zathura);

/**
 * Drop the reading guide, when the document is closed.
 *
 * @param zathura The zathura session
 */
void zathura_reading_reset(zathura_t* zathura);

#endif // ZATHURA_READING_H
