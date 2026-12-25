/* mirb_term.c: mirb の端末を neo9 のシステムコールで動かす。キーの読み方と画面の書き方は mruby 4.0.0 のもの */
#include "mirb_term.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <os9.h>

mrb_bool mirb_term_init(mirb_term *term) {
  memset(term, 0, sizeof *term);
  if (!isatty(0) || !isatty(1)) return FALSE;
  term->supported = TRUE;
  if (!getenv("TERM")) setenv("TERM", "xterm-256color", 1);   /* 色を付ける */
  mirb_term_get_size(term);
  return TRUE;
}
void mirb_term_cleanup(mirb_term *term) { mirb_term_raw_disable(term); }
mrb_bool mirb_term_raw_enable(mirb_term *term) {
  if (!term->supported) return FALSE;
  fflush(stdout);
  if (!term->raw_mode) I_SetStt(0, SS_Opt, 0);
  term->raw_mode = TRUE;
  return TRUE;
}
void mirb_term_raw_disable(mirb_term *term) {
  fflush(stdout);
  if (term->raw_mode) I_SetStt(0, SS_Opt, 1);
  term->raw_mode = FALSE;
}
void mirb_term_get_size(mirb_term *term) {
  Opt o;
  term->cols = 80; term->rows = 24;
  if (I_GetStt(1, SS_Opt, &o) >= 0 && o.cols) { term->cols = o.cols; term->rows = o.rows; }
}
mirb_bg_color mirb_term_query_bg_color(int timeout_ms) { (void)timeout_ms; return MIRB_BG_DARK; }

int
mirb_term_read_key(mirb_term *term)
{
  unsigned char c;
  ssize_t nread;

  (void)term;  /* unused in POSIX implementation */

  /* Read first character */
  while ((nread = I_Read(0, &c, 1)) != 1) {
    if (nread == -E_Signal) return MIRB_KEY_CTRL_C;
    if (nread <= 0) return MIRB_KEY_NONE;
  }

  /* Handle escape sequences */
  if (c == 27) {
    unsigned char seq[3];

    /* 矢印などのキーは、続きの文字がもう届いている */
    if (I_GetStt(0, SS_Ready, 0) < 0) {
      return MIRB_KEY_ESC;  /* Just ESC key */
    }

    if (I_Read(0, &seq[0], 1) != 1) return MIRB_KEY_ESC;

    /* Alt+key combinations (ESC followed by letter) */
    if (seq[0] >= 'a' && seq[0] <= 'z') {
      switch (seq[0]) {
      case 'b': return MIRB_KEY_ALT_B;
      case 'f': return MIRB_KEY_ALT_F;
      case 'd': return MIRB_KEY_ALT_D;
      default: return MIRB_KEY_ESC;
      }
    }

    /* CSI sequences: ESC [ ... */
    if (seq[0] == '[') {
      if (I_Read(0, &seq[1], 1) != 1) return MIRB_KEY_ESC;

      /* Numeric sequences: ESC [ N ~ */
      if (seq[1] >= '0' && seq[1] <= '9') {
        if (I_Read(0, &seq[2], 1) != 1) return MIRB_KEY_ESC;
        if (seq[2] == '~') {
          switch (seq[1]) {
          case '1': return MIRB_KEY_HOME;
          case '3': return MIRB_KEY_DELETE;
          case '4': return MIRB_KEY_END;
          case '7': return MIRB_KEY_HOME;
          case '8': return MIRB_KEY_END;
          }
        }
        return MIRB_KEY_ESC;
      }

      /* Letter sequences: ESC [ A/B/C/D/H/F */
      switch (seq[1]) {
      case 'A': return MIRB_KEY_UP;
      case 'B': return MIRB_KEY_DOWN;
      case 'C': return MIRB_KEY_RIGHT;
      case 'D': return MIRB_KEY_LEFT;
      case 'H': return MIRB_KEY_HOME;
      case 'F': return MIRB_KEY_END;
      }
      return MIRB_KEY_ESC;
    }

    /* SS3 sequences: ESC O ... */
    if (seq[0] == 'O') {
      if (I_Read(0, &seq[1], 1) != 1) return MIRB_KEY_ESC;
      switch (seq[1]) {
      case 'A': return MIRB_KEY_UP;
      case 'B': return MIRB_KEY_DOWN;
      case 'C': return MIRB_KEY_RIGHT;
      case 'D': return MIRB_KEY_LEFT;
      case 'H': return MIRB_KEY_HOME;
      case 'F': return MIRB_KEY_END;
      }
      return MIRB_KEY_ESC;
    }

    return MIRB_KEY_ESC;
  }

  /* Handle Ctrl+H as backspace (some terminals send this) */
  if (c == 8) return MIRB_KEY_BACKSPACE;

  return (int)c;
}

/*
 * ANSI escape sequence functions (platform-independent)
 */

void
mirb_term_cursor_up(int n)
{
  if (n > 0) printf("\033[%dA", n);
}

void
mirb_term_cursor_down(int n)
{
  if (n > 0) printf("\033[%dB", n);
}

void
mirb_term_cursor_right(int n)
{
  if (n > 0) printf("\033[%dC", n);
}

void
mirb_term_cursor_left(int n)
{
  if (n > 0) printf("\033[%dD", n);
}

void
mirb_term_cursor_col(int col)
{
  printf("\033[%dG", col);
}

void
mirb_term_clear_line(void)
{
  printf("\033[2K");
}

void
mirb_term_clear_to_end(void)
{
  printf("\033[K");
}

void
mirb_term_clear_screen(void)
{
  printf("\033[2J\033[H");
}

void
mirb_term_flush(void)
{
  fflush(stdout);
}

void
mirb_term_clear_below(void)
{
  printf("\033[J");
}
