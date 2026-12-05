/* SPDX-License-Identifier: Zlib */

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <girara/log.h>
#include <girara-gtk/settings.h>

#include "adjustment.h"
#include "document-widget.h"
#include "document.h"
#include "page-widget.h"
#include "page.h"
#include "reading.h"
#include "utils.h"

/* Sentences of a page */

static const size_t no_position = (size_t)-1;

/* the line with the largest text of a line tells where the line is and how large its text is */
typedef struct reading_line_s {
  double top;    /**< Upper edge of the line */
  double height; /**< Height of the line */
  bool valid;    /**< false if the line has no text */
} reading_line_t;

static bool is_blank(const zathura_visual_text_t* text, size_t pos) {
  return g_unichar_isspace(text->chars[pos]) == TRUE;
}

static bool has_size(const zathura_visual_text_t* text, size_t pos) {
  const zathura_rectangle_t* rect = &text->rects[pos];
  return rect->x2 > rect->x1 && rect->y2 > rect->y1;
}

/* the line that contains pos, or that ends with the newline at pos */
static reading_line_t line_at(const zathura_visual_text_t* text, size_t pos) {
  size_t start = pos;
  while (start > 0 && text->chars[start - 1] != '\n') {
    --start;
  }

  reading_line_t line = {0, 0, false};
  for (size_t idx = start; idx < text->n && text->chars[idx] != '\n'; ++idx) {
    if (is_blank(text, idx) == true || has_size(text, idx) == false) {
      continue;
    }
    const double height = text->rects[idx].y2 - text->rects[idx].y1;
    if (line.valid == false || height > line.height) {
      line.top    = text->rects[idx].y1;
      line.height = height;
      line.valid  = true;
    }
  }
  return line;
}

static int double_compare(const void* a, const void* b) {
  const double x = *(const double*)a;
  const double y = *(const double*)b;
  return (x > y) - (x < y);
}

/* the usual distance between the upper edges of two lines of the page, 0 if it is not known */
static double usual_pitch(const zathura_visual_text_t* text) {
  size_t n_lines = 1;
  for (size_t idx = 0; idx < text->n; ++idx) {
    if (text->chars[idx] == '\n') {
      ++n_lines;
    }
  }

  double* pitches = g_try_malloc_n(n_lines, sizeof(double));
  if (pitches == NULL) {
    return 0;
  }

  size_t n_pitches        = 0;
  reading_line_t previous = {0, 0, false};
  size_t start            = 0;
  while (start < text->n) {
    size_t end = start;
    while (end < text->n && text->chars[end] != '\n') {
      ++end;
    }

    const reading_line_t line = line_at(text, start);
    if (line.valid == true) {
      /* lines next to each other and the first line of a column tell nothing */
      if (previous.valid == true && line.top - previous.top > 0.5 * fmin(line.height, previous.height)) {
        pitches[n_pitches++] = line.top - previous.top;
      }
      previous = line;
    }
    start = end + 1;
  }

  double pitch = 0;
  if (n_pitches >= 3) {
    qsort(pitches, n_pitches, sizeof(double), double_compare);
    pitch = pitches[n_pitches / 2];
  }
  g_free(pitches);
  return pitch;
}

/* true if the text after the newline at pos does not continue the text before it */
static bool is_paragraph_break(const zathura_visual_text_t* text, size_t pos, double pitch) {
  size_t next = pos + 1;
  while (next < text->n && is_blank(text, next) == true) {
    if (text->chars[next] == '\n') {
      /* an empty line */
      return true;
    }
    ++next;
  }
  if (next >= text->n) {
    return false;
  }

  const reading_line_t before = line_at(text, pos);
  const reading_line_t after  = line_at(text, next);
  if (before.valid == false || after.valid == false) {
    return false;
  }

  /* a heading and the text below it */
  const double smaller = fmin(before.height, after.height);
  const double larger  = fmax(before.height, after.height);
  if (larger > 1.25 * smaller) {
    return true;
  }

  /* more space than between the lines of a paragraph */
  return pitch > 0 && after.top - before.top > 1.4 * pitch;
}

static bool is_closer(gunichar c) {
  static const gunichar closers[] = {')', ']', '"', '\'', 0x201D, 0x2019, 0x00BB, 0x300D, 0x300F, 0xFF09, 0xFF3D, 0x3011};
  for (size_t idx = 0; idx < G_N_ELEMENTS(closers); ++idx) {
    if (c == closers[idx]) {
      return true;
    }
  }
  return false;
}

/* ends a sentence only before a blank */
static bool is_terminator(gunichar c) {
  return c == '.' || c == '!' || c == '?';
}

/* 。 ！ ？ ． end a sentence without a blank after them */
static bool is_wide_terminator(gunichar c) {
  return c == 0x3002 || c == 0xFF01 || c == 0xFF1F || c == 0xFF0E;
}

/* true if the full stop at pos belongs to an abbreviation or an initial and does not end a sentence */
static bool is_abbreviation(const zathura_visual_text_t* text, size_t pos) {
  static const char* const abbreviations[] = {"fig", "figs", "eq",  "eqs", "ref", "refs", "sec",    "vs",   "al",
                                              "cf",  "dr",   "mr",  "mrs", "ms",  "prof", "approx", "resp", "no"};

  size_t start = pos;
  while (start > 0 && g_unichar_isalpha(text->chars[start - 1]) == TRUE) {
    --start;
  }
  const size_t length = pos - start;
  if (length == 0) {
    return false;
  }

  /* initials as in J. Smith, and the letters of e.g. and i.e. */
  if (length == 1) {
    if (g_unichar_isupper(text->chars[start]) == TRUE) {
      return start == 0 || g_unichar_isalnum(text->chars[start - 1]) == FALSE;
    }
    return start > 0 && text->chars[start - 1] == '.';
  }

  size_t next = pos + 1;
  while (next < text->n && is_blank(text, next) == true) {
    ++next;
  }

  for (size_t idx = 0; idx < G_N_ELEMENTS(abbreviations); ++idx) {
    const char* abbreviation = abbreviations[idx];
    if (strlen(abbreviation) != length) {
      continue;
    }
    bool equal = true;
    for (size_t offset = 0; offset < length && equal == true; ++offset) {
      equal = g_unichar_tolower(text->chars[start + offset]) == (gunichar)abbreviation[offset];
    }
    if (equal == false) {
      continue;
    }
    /* "no" is only an abbreviation in front of a number */
    if (strcmp(abbreviation, "no") == 0) {
      return next < text->n && g_unichar_isdigit(text->chars[next]) == TRUE;
    }
    return true;
  }
  return false;
}

/* If a sentence ends with the character at pos, return its last character, which is after pos if closing quotes or
 * brackets follow. Otherwise return no_position. */
static size_t sentence_end(const zathura_visual_text_t* text, size_t pos) {
  const gunichar c = text->chars[pos];
  if (is_wide_terminator(c) == true) {
    size_t end = pos;
    while (end + 1 < text->n && (is_wide_terminator(text->chars[end + 1]) == true || is_closer(text->chars[end + 1]))) {
      ++end;
    }
    return end;
  }
  if (is_terminator(c) == false) {
    return no_position;
  }

  size_t end = pos;
  while (end + 1 < text->n && (is_terminator(text->chars[end + 1]) == true || is_closer(text->chars[end + 1]))) {
    ++end;
  }
  /* inside of numbers and addresses */
  if (end + 1 < text->n && is_blank(text, end + 1) == false) {
    return no_position;
  }

  if (c == '.' && end == pos) {
    if (is_abbreviation(text, pos) == true) {
      return no_position;
    }
    size_t next = pos + 1;
    while (next < text->n && is_blank(text, next) == true) {
      ++next;
    }
    if (next < text->n && g_unichar_islower(text->chars[next]) == TRUE) {
      return no_position;
    }
  }
  return end;
}

zathura_reading_span_t* zathura_reading_sentences(const zathura_visual_text_t* text, size_t* n) {
  g_return_val_if_fail(n != NULL, NULL);
  *n = 0;
  if (text == NULL || text->n == 0) {
    return NULL;
  }

  GArray* spans      = g_array_new(FALSE, FALSE, sizeof(zathura_reading_span_t));
  const double pitch = usual_pitch(text);
  size_t first       = no_position;
  size_t last        = 0;
  bool has_text      = false;

  for (size_t idx = 0; idx <= text->n; ++idx) {
    bool end = idx == text->n;
    if (end == false) {
      if (is_blank(text, idx) == true) {
        end = first != no_position && text->chars[idx] == '\n' && is_paragraph_break(text, idx, pitch) == true;
      } else {
        if (first == no_position) {
          first = idx;
        }
        const size_t stop = sentence_end(text, idx);
        if (stop != no_position) {
          for (; idx < stop; ++idx) {
            has_text = has_text || g_unichar_isalnum(text->chars[idx]) == TRUE;
          }
          end = true;
        }
        has_text = has_text || g_unichar_isalnum(text->chars[idx]) == TRUE;
        last     = idx;
      }
    }

    if (end == true) {
      /* bullets and rules are not worth a stop */
      if (first != no_position && has_text == true) {
        const zathura_reading_span_t span = {first, last};
        g_array_append_val(spans, span);
      }
      first    = no_position;
      has_text = false;
    }
  }

  *n = spans->len;
  return (zathura_reading_span_t*)g_array_free(spans, spans->len == 0);
}

girara_list_t* zathura_reading_rectangles(const zathura_visual_text_t* text, size_t first, size_t last) {
  g_return_val_if_fail(text != NULL, NULL);

  girara_list_t* list = girara_list_new_with_free(g_free);
  if (list == NULL) {
    return NULL;
  }

  zathura_rectangle_t* current = NULL;
  for (size_t idx = first; idx <= last && idx < text->n; ++idx) {
    if (text->chars[idx] == '\n') {
      current = NULL;
      continue;
    }
    if (is_blank(text, idx) == true || has_size(text, idx) == false) {
      continue;
    }

    /* text that is not on the line, even without a newline in front of it, gets its own rectangle */
    const zathura_rectangle_t* rect = &text->rects[idx];
    if (current != NULL && (rect->y2 <= current->y1 || rect->y1 >= current->y2)) {
      current = NULL;
    }

    if (current == NULL) {
      current = g_memdup2(rect, sizeof(zathura_rectangle_t));
      girara_list_append(list, current);
    } else {
      current->x1 = fmin(current->x1, rect->x1);
      current->y1 = fmin(current->y1, rect->y1);
      current->x2 = fmax(current->x2, rect->x2);
      current->y2 = fmax(current->y2, rect->y2);
    }
  }

  return list;
}

/* Reading guide */

struct zathura_reading_s {
  unsigned int page;             /**< Page of the highlighted sentence */
  zathura_visual_text_t text;    /**< Text of the page */
  zathura_reading_span_t* spans; /**< Sentences of the page */
  size_t n_spans;                /**< Number of sentences of the page */
  size_t index;                  /**< Highlighted sentence */
  bool drawn;                    /**< A page widget shows the highlight */
  unsigned int drawn_page;       /**< The page whose widget shows the highlight */
};

typedef struct zathura_reading_s zathura_reading_t;

/* part of the document that the highlighted sentence takes, in the units of the document position */
typedef struct reading_extent_s {
  double x;            /**< Center of the first character */
  double first_top;    /**< Upper edge of the first character */
  double first_bottom; /**< Lower edge of the first character */
  double top;          /**< Upper edge of the first and last character */
  double bottom;       /**< Lower edge of the first and last character */
} reading_extent_t;

static void reading_page_clear(zathura_reading_t* reading) {
  g_clear_pointer(&reading->text.chars, g_free);
  g_clear_pointer(&reading->spans, g_free);
  reading->text.rects = NULL;
  reading->text.n     = 0;
  reading->n_spans    = 0;
}

/* take the sentences of a page. On failure, and if the page has no sentences, nothing changes. */
static bool reading_load_page(zathura_t* zathura, zathura_reading_t* reading, unsigned int page_index) {
  zathura_page_t* page = zathura_document_get_page(zathura_get_document(zathura), page_index);
  if (page == NULL) {
    return false;
  }

  const zathura_text_layout_t* layout = zathura_page_get_text_layout(page, NULL);
  if (layout == NULL || layout->text == NULL || layout->n_rects == 0) {
    return false;
  }

  glong n         = 0;
  gunichar* chars = g_utf8_to_ucs4_fast(layout->text, -1, &n);
  if (chars == NULL || (size_t)n != layout->n_rects) {
    g_free(chars);
    return false;
  }

  const zathura_visual_text_t text = {.chars = chars, .rects = layout->rects, .n = n};
  size_t n_spans                   = 0;
  zathura_reading_span_t* spans    = zathura_reading_sentences(&text, &n_spans);
  if (spans == NULL) {
    g_free(chars);
    return false;
  }

  reading_page_clear(reading);
  reading->page    = page_index;
  reading->text    = text;
  reading->spans   = spans;
  reading->n_spans = n_spans;
  reading->index   = 0;
  return true;
}

/* upper and lower edge of the viewport in the units of the document position */
static bool reading_viewport(zathura_t* zathura, double* top, double* bottom, double* half_w) {
  unsigned int doc_height = 0;
  unsigned int doc_width  = 0;
  zathura_document_widget_get_document_size(zathura->ui.document_widget, &doc_height, &doc_width);
  unsigned int view_height = 0;
  unsigned int view_width  = 0;
  zathura_document_widget_get_viewport_size(zathura->ui.document_widget, &view_height, &view_width);
  if (doc_height == 0 || doc_width == 0 || view_height == 0 || view_width == 0) {
    return false;
  }

  const double position = zathura_document_widget_get_position_y(zathura->ui.document_widget);
  const double half_h   = view_height / 2.0 / doc_height;
  *top                  = position - half_h;
  *bottom               = position + half_h;
  *half_w               = view_width / 2.0 / doc_width;
  return true;
}

/* where a character of a page is in the document, in the units of the document position */
static bool reading_char_position(zathura_t* zathura, unsigned int page_index, zathura_rectangle_t rect, double* x,
                                  double* top, double* bottom) {
  ZathuraPageWidget* widget = zathura_document_widget_ensure_page(zathura->ui.document_widget, page_index);
  unsigned int doc_height   = 0;
  unsigned int doc_width    = 0;
  zathura_document_widget_get_document_size(zathura->ui.document_widget, &doc_height, &doc_width);
  if (widget == NULL || doc_height == 0 || doc_width == 0) {
    return false;
  }

  const zathura_rectangle_t scaled = zathura_page_widget_recalc_rectangle(widget, rect);
  unsigned int cell_height         = 0;
  unsigned int cell_width          = 0;
  zathura_document_widget_get_cell_size(zathura->ui.document_widget, page_index, &cell_height, &cell_width);

  /* center of the page, then the offset from it */
  double center_x = 0;
  double center_y = 0;
  page_number_to_position(zathura->ui.document_widget, page_index, 0.5, 0.5, &center_x, &center_y);
  *x      = center_x + ((scaled.x1 + scaled.x2) / 2 - cell_width / 2.0) / doc_width;
  *top    = center_y + (fmin(scaled.y1, scaled.y2) - cell_height / 2.0) / doc_height;
  *bottom = center_y + (fmax(scaled.y1, scaled.y2) - cell_height / 2.0) / doc_height;
  return true;
}

static bool reading_extent(zathura_t* zathura, const zathura_reading_t* reading, size_t index,
                           reading_extent_t* extent) {
  const zathura_reading_span_t* span = &reading->spans[index];
  double last_x                      = 0;
  double last_top                    = 0;
  double last_bottom                 = 0;
  if (reading_char_position(zathura, reading->page, reading->text.rects[span->first], &extent->x, &extent->first_top,
                            &extent->first_bottom) == false ||
      reading_char_position(zathura, reading->page, reading->text.rects[span->last], &last_x, &last_top,
                            &last_bottom) == false) {
    return false;
  }

  extent->top    = fmin(extent->first_top, last_top);
  extent->bottom = fmax(extent->first_bottom, last_bottom);
  return true;
}

/* the first sentence of the page that starts in view. Without one, the last sentence of the page. */
static size_t reading_first_in_view(zathura_t* zathura, const zathura_reading_t* reading) {
  double top    = 0;
  double bottom = 0;
  double half_w = 0;
  if (reading_viewport(zathura, &top, &bottom, &half_w) == false) {
    return 0;
  }

  for (size_t idx = 0; idx < reading->n_spans; ++idx) {
    reading_extent_t extent;
    if (reading_extent(zathura, reading, idx, &extent) == false) {
      return 0;
    }
    if (extent.first_top >= top) {
      return idx;
    }
  }
  return reading->n_spans - 1;
}

static bool reading_in_view(zathura_t* zathura, const zathura_reading_t* reading) {
  double top    = 0;
  double bottom = 0;
  double half_w = 0;
  reading_extent_t extent;
  if (reading_viewport(zathura, &top, &bottom, &half_w) == false ||
      reading_extent(zathura, reading, reading->index, &extent) == false) {
    return true;
  }
  return extent.bottom >= top && extent.top <= bottom;
}

static void reading_clear_drawn(zathura_t* zathura, zathura_reading_t* reading) {
  if (reading->drawn == false) {
    return;
  }

  ZathuraPageWidget* widget = zathura_page_get_widget_by_number(zathura, reading->drawn_page);
  if (widget != NULL) {
    zathura_page_widget_set_reading(widget, NULL);
  }
  reading->drawn = false;
}

static void reading_draw(zathura_t* zathura) {
  zathura_reading_t* reading = zathura->reading;
  if (reading->drawn == true && reading->drawn_page != reading->page) {
    reading_clear_drawn(zathura, reading);
  }

  ZathuraPageWidget* widget = zathura_document_widget_ensure_page(zathura->ui.document_widget, reading->page);
  if (widget == NULL) {
    return;
  }

  const zathura_reading_span_t* span = &reading->spans[reading->index];
  zathura_page_widget_set_reading(widget, zathura_reading_rectangles(&reading->text, span->first, span->last));
  reading->drawn      = true;
  reading->drawn_page = reading->page;
  girara_debug("reading guide: page %u, sentence %zu of %zu, characters %zu to %zu", reading->page + 1,
               reading->index + 1, reading->n_spans, span->first, span->last);
}

/* scroll as little as needed to show the sentence. If it does not fit, show where it starts. */
static void reading_scroll(zathura_t* zathura) {
  const zathura_reading_t* reading = zathura->reading;
  double view_top                  = 0;
  double view_bottom               = 0;
  double half_w                    = 0;
  reading_extent_t extent;
  if (reading_viewport(zathura, &view_top, &view_bottom, &half_w) == false ||
      reading_extent(zathura, reading, reading->index, &extent) == false) {
    return;
  }

  const double half_h = (view_bottom - view_top) / 2;
  const double margin = fmin(1.5 * (extent.first_bottom - extent.first_top), half_h / 2);
  double top          = extent.top - margin;
  double bottom       = extent.bottom + margin;
  if (bottom - top > 2 * half_h) {
    top    = extent.first_top - margin;
    bottom = extent.first_bottom + margin;
  }

  const double old_x = zathura_document_widget_get_position_x(zathura->ui.document_widget);
  const double old_y = zathura_document_widget_get_position_y(zathura->ui.document_widget);
  double new_x       = old_x;
  double new_y       = old_y;
  if (top < view_top) {
    new_y = top + half_h;
  } else if (bottom > view_bottom) {
    new_y = bottom - half_h;
  }
  if (fabs(extent.x - old_x) > half_w) {
    new_x = extent.x;
  }

  if (new_x != old_x || new_y != old_y) {
    position_set(zathura, new_x, new_y);
  }
}

/* highlight the first sentence in view of the current page, or of one of the pages after it if it has no text */
static bool reading_anchor(zathura_t* zathura, zathura_reading_t* reading) {
  /* pages without text, like a cover */
  static const unsigned int max_pages = 5;

  zathura_document_t* document       = zathura_get_document(zathura);
  const unsigned int number_of_pages = zathura_document_get_number_of_pages(document);
  const unsigned int current         = zathura_document_widget_get_current_page_number(zathura->ui.document_widget);

  for (unsigned int page = current; page < number_of_pages && page - current < max_pages; ++page) {
    if (reading_load_page(zathura, reading, page) == true) {
      reading->index = page == current ? reading_first_in_view(zathura, reading) : 0;
      return true;
    }
  }
  return false;
}

static void reading_free(zathura_reading_t* reading) {
  reading_page_clear(reading);
  g_free(reading);
}

bool zathura_reading_start(zathura_t* zathura) {
  g_return_val_if_fail(zathura != NULL, false);

  if (zathura->reading != NULL) {
    return true;
  }
  if (zathura_has_document(zathura) == false || zathura->ui.document_widget == NULL) {
    return false;
  }

  zathura_reading_t* reading = g_try_malloc0(sizeof(zathura_reading_t));
  if (reading == NULL) {
    return false;
  }
  if (reading_anchor(zathura, reading) == false) {
    reading_free(reading);
    return false;
  }

  zathura->reading = reading;
  reading_draw(zathura);
  return true;
}

void zathura_reading_stop(zathura_t* zathura) {
  g_return_if_fail(zathura != NULL);

  if (zathura->reading == NULL) {
    return;
  }
  reading_clear_drawn(zathura, zathura->reading);
  g_clear_pointer(&zathura->reading, reading_free);
}

void zathura_reading_toggle(zathura_t* zathura) {
  g_return_if_fail(zathura != NULL);

  if (zathura->reading != NULL) {
    zathura_reading_stop(zathura);
  } else {
    zathura_reading_start(zathura);
  }
}

/* move to the next sentence with text, on this page or on a following or preceding one */
static bool reading_step(zathura_t* zathura, bool forward) {
  zathura_reading_t* reading = zathura->reading;
  if (forward == true && reading->index + 1 < reading->n_spans) {
    ++reading->index;
    return true;
  }
  if (forward == false && reading->index > 0) {
    --reading->index;
    return true;
  }

  const unsigned int number_of_pages = zathura_document_get_number_of_pages(zathura_get_document(zathura));
  unsigned int page                  = reading->page;
  while (forward == true ? page + 1 < number_of_pages : page > 0) {
    page = forward == true ? page + 1 : page - 1;
    if (reading_load_page(zathura, reading, page) == true) {
      reading->index = forward == true ? 0 : reading->n_spans - 1;
      return true;
    }
  }
  return false;
}

void zathura_reading_move(zathura_t* zathura, bool forward, unsigned int count) {
  g_return_if_fail(zathura != NULL);

  if (zathura->reading == NULL) {
    zathura_reading_start(zathura);
    return;
  }

  /* after scrolling away, continue with what is on the screen */
  zathura_reading_t* reading = zathura->reading;
  if (reading_in_view(zathura, reading) == false) {
    if (reading_anchor(zathura, reading) == true) {
      reading_draw(zathura);
    }
    return;
  }

  for (unsigned int step = 0; step < MAX(count, 1u); ++step) {
    if (reading_step(zathura, forward) == false) {
      break;
    }
  }
  reading_draw(zathura);
  reading_scroll(zathura);
}

void zathura_reading_document_opened(zathura_t* zathura) {
  g_return_if_fail(zathura != NULL);

  bool enabled = false;
  girara_setting_get(zathura->ui.session, "reading-guide", &enabled);
  if (enabled == true) {
    zathura_reading_start(zathura);
  }
}

void zathura_reading_reset(zathura_t* zathura) {
  g_return_if_fail(zathura != NULL);

  zathura_reading_stop(zathura);
}
