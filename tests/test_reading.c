/* SPDX-License-Identifier: Zlib */

#include <string.h>

#include "reading.h"

/* lay out a text on a grid: every character is 10 wide and every line 20 high */
typedef struct {
  zathura_visual_text_t text;
  zathura_rectangle_t* rects;
} grid_text_t;

static grid_text_t* grid_text_new(const char* str) {
  grid_text_t* grid = g_try_malloc0(sizeof(grid_text_t));
  g_assert_nonnull(grid);
  glong n          = 0;
  grid->text.chars = g_utf8_to_ucs4_fast(str, -1, &n);
  grid->text.n     = n;
  grid->rects      = g_try_malloc0(MAX(n, 1) * sizeof(zathura_rectangle_t));
  g_assert_nonnull(grid->rects);

  unsigned int line = 0;
  unsigned int col  = 0;
  for (glong idx = 0; idx < n; ++idx) {
    grid->rects[idx] = (zathura_rectangle_t){col * 10.0, line * 20.0, col * 10.0 + 10, line * 20.0 + 20};
    if (grid->text.chars[idx] == '\n') {
      ++line;
      col = 0;
    } else {
      ++col;
    }
  }
  grid->text.rects = grid->rects;
  return grid;
}

static void grid_text_free(grid_text_t* grid) {
  g_free(grid->text.chars);
  g_free(grid->rects);
  g_free(grid);
}

/* the sentences of a text, each followed by | */
static char* sentences(const grid_text_t* grid) {
  size_t n                      = 0;
  zathura_reading_span_t* spans = zathura_reading_sentences(&grid->text, &n);
  GString* joined               = g_string_new(NULL);
  for (size_t idx = 0; idx < n; ++idx) {
    g_assert_cmpuint(spans[idx].first, <=, spans[idx].last);
    g_assert_cmpuint(spans[idx].last, <, grid->text.n);
    for (size_t pos = spans[idx].first; pos <= spans[idx].last; ++pos) {
      const gunichar c = grid->text.chars[pos];
      g_string_append_unichar(joined, c == '\n' ? ' ' : c);
    }
    g_string_append_c(joined, '|');
  }
  g_free(spans);
  return g_string_free(joined, FALSE);
}

static void assert_sentences(const char* str, const char* expected) {
  grid_text_t* grid = grid_text_new(str);
  char* found       = sentences(grid);
  g_assert_cmpstr(found, ==, expected);
  g_free(found);
  grid_text_free(grid);
}

static void test_terminators(void) {
  assert_sentences("One two. Three four! Five? Six", "One two.|Three four!|Five?|Six|");
  /* over the end of a line */
  assert_sentences("One two\nthree. Four\nfive.", "One two three.|Four five.|");
  /* quotes and brackets stay with their sentence */
  assert_sentences("He said \"no.\" Then (yes.) Go on?! Done.", "He said \"no.\"|Then (yes.)|Go on?!|Done.|");
  /* numbers and addresses */
  assert_sentences("Pi is 3.14 or so. See a.b.org now.", "Pi is 3.14 or so.|See a.b.org now.|");
  assert_sentences("", "");
  assert_sentences("  \n \n", "");
  /* no text */
  assert_sentences("* . *", "");
}

static void test_abbreviations(void) {
  assert_sentences("See Fig. 2 and Eq. 3 here. Next.", "See Fig. 2 and Eq. 3 here.|Next.|");
  assert_sentences("Smith et al. (2020) and J. Doe agree. Next.", "Smith et al. (2020) and J. Doe agree.|Next.|");
  assert_sentences("Use e.g. this, i.e. that. Next.", "Use e.g. this, i.e. that.|Next.|");
  assert_sentences("It is approx. the same. Next.", "It is approx. the same.|Next.|");
  /* "no" is an abbreviation in front of a number only */
  assert_sentences("Take No. 5 now. He said no. Next.", "Take No. 5 now.|He said no.|Next.|");
}

static void test_wide(void) {
  assert_sentences("これは文です。次の文です！最後？", "これは文です。|次の文です！|最後？|");
  assert_sentences("「はい。」と言った。\n次の行に\n続く。", "「はい。」|と言った。|次の行に 続く。|");
}

static void test_paragraphs(void) {
  /* an empty line */
  assert_sentences("A heading\n\nSome text\ngoes on. More.", "A heading|Some text goes on.|More.|");

  /* more space than between the other lines */
  grid_text_t* grid = grid_text_new("Title\nline one\nline two\nline three\nline four.");
  for (size_t idx = 6; idx < grid->text.n; ++idx) {
    grid->rects[idx].y1 += 30;
    grid->rects[idx].y2 += 30;
  }
  char* found = sentences(grid);
  g_assert_cmpstr(found, ==, "Title|line one line two line three line four.|");
  g_free(found);
  grid_text_free(grid);

  /* larger text */
  grid = grid_text_new("Title\nline one\nline two.");
  for (size_t idx = 0; idx < 5; ++idx) {
    grid->rects[idx].y1 -= 10;
  }
  found = sentences(grid);
  g_assert_cmpstr(found, ==, "Title|line one line two.|");
  g_free(found);
  grid_text_free(grid);

  /* the next column starts higher on the page and continues the sentence */
  grid = grid_text_new("one\ntwo\nthree\nfour\nfive.");
  for (size_t idx = 14; idx < grid->text.n; ++idx) {
    grid->rects[idx].y1 -= 60;
    grid->rects[idx].y2 -= 60;
  }
  found = sentences(grid);
  g_assert_cmpstr(found, ==, "one two three four five.|");
  g_free(found);
  grid_text_free(grid);
}

static void test_rectangles(void) {
  grid_text_t* grid = grid_text_new("Ab cd.\nEf gh. Ij");
  size_t n          = 0;
  zathura_reading_span_t* spans = zathura_reading_sentences(&grid->text, &n);
  g_assert_cmpuint(n, ==, 3);
  g_assert_cmpuint(spans[1].first, ==, 7);
  g_assert_cmpuint(spans[1].last, ==, 12);

  /* one rectangle per line */
  girara_list_t* list = zathura_reading_rectangles(&grid->text, 3, 9);
  g_assert_nonnull(list);
  g_assert_cmpuint(girara_list_size(list), ==, 2);
  const zathura_rectangle_t* rect = girara_list_nth(list, 0);
  g_assert_cmpfloat(rect->x1, ==, 30);
  g_assert_cmpfloat(rect->x2, ==, 60);
  g_assert_cmpfloat(rect->y1, ==, 0);
  g_assert_cmpfloat(rect->y2, ==, 20);
  rect = girara_list_nth(list, 1);
  g_assert_cmpfloat(rect->x1, ==, 0);
  g_assert_cmpfloat(rect->x2, ==, 20);
  g_assert_cmpfloat(rect->y1, ==, 20);
  g_assert_cmpfloat(rect->y2, ==, 40);
  girara_list_free(list);

  g_free(spans);
  grid_text_free(grid);
}

int main(int argc, char* argv[]) {
  g_test_init(&argc, &argv, NULL);
  g_test_add_func("/reading/terminators", test_terminators);
  g_test_add_func("/reading/abbreviations", test_abbreviations);
  g_test_add_func("/reading/wide", test_wide);
  g_test_add_func("/reading/paragraphs", test_paragraphs);
  g_test_add_func("/reading/rectangles", test_rectangles);
  return g_test_run();
}
