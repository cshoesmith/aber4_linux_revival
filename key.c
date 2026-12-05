/*
**  Keyboard input functions
*/

#include <stdlib.h>
#include <unistd.h>
#include <termios.h>
#include <sys/socket.h>
#include "kernel.h"
#include "key.h"
#include "bprintf.h"
#include "pflags.h"
#include "macros.h"

static char *pr_bf;
static tcflag_t save_flag = 0;
static int save_valid = 0;
static int key_last_cr = 0;
static int telnet_inited = 0;
int key_echo = False;

static int is_net_socket(void)
{
  struct sockaddr sa;
  socklen_t len = sizeof(sa);
  return (!isatty(fileno(stdin)) && getpeername(fileno(stdin), &sa, &len) == 0);
}

static void telnet_init_once(void)
{
  if (telnet_inited || !is_net_socket())
    return;
  telnet_inited = 1;
  /* RFC 854: Tell client server will handle echo + suppress go-ahead so
   * Backspace (\b \b) and hidden password prompts work in Windows telnet. */
  fputs("\377\373\001\377\373\003", stdout);
  fflush(stdout);
}

void keysetup()
{
  struct termios x;

  if (tcgetattr(fileno(stdin), &x) == 0) {
    save_flag = x.c_lflag;
    save_valid = 1;
    x.c_lflag &= ~(ECHO | ICANON);
    tcsetattr(fileno(stdin), TCSANOW, &x);
  }
}

void keysetback()
{
  struct termios x;

  if (save_valid && tcgetattr(fileno(stdin), &x) == 0) {
    x.c_lflag = save_flag;
    tcsetattr(fileno(stdin), TCSANOW, &x);
  }
}

int keyecho(int n)
{
  if (isatty(fileno(stdin)) || is_net_socket())
    return (key_echo = n);
  else {
    key_echo = False;
    return (True);
  }
}

void keyinit(void)
{
  telnet_init_once();
  keyecho (True);
}

char hilite[] = "\001A\033[36m\377";
char lolite[] = "\001A\033[37m\377";

static void key_prompt(void)
{
  dcprnt (hilite, stdout);
  dcprnt (pr_bf, stdout);
  dcprnt (lolite, stdout);
}

void key_reprint()
{
  int tmp;

  if (pr_due && key_mode) {
    tmp = snoopd;
    snoopd = 0;
    key_prompt();
    dcprnt(key_buff, stdout);
    fflush(stdout);
    snoopd = tmp;
  }
  pr_due = False;
}

void
key_input (char *ppt, int len_max)
{
  int len_cur, x, tmp;

  bflush();
  key_mode = True;
  pr_bf = ppt;
  key_prompt();
  key_buff[len_cur = 0] = '\0';

  while (1)
    {
      pr_due = False;
      fflush(stdout);

      if (feof(stdin))
	{
	  loseme();
	  exit(2);
	}

      switch (x = getchar()) {

      case EOF:
	loseme();
	exit(2);

      case 'H' & 0x1F:
      case 127:
	key_last_cr = 0;
	if (len_cur)
	  {
	    if (key_echo)
	      dcprnt("\b \b", stdout);
	    key_buff[--len_cur] = '\0';
	  }
	continue;

      /* SOCKET HACK: handle \r\n, \r\0 (RFC 854 telnet CR), and bare \n */
      case '\r':
	if (key_echo)
	  {
	    dcprnt("\n", stdout);
	    bflush();
	    fflush(stdout);
	  }
	key_mode = False;
	key_last_cr = 1;
	return;

      case '\n':
	if (key_last_cr)
	  {
	    key_last_cr = 0;
	    continue;
	  }
	if (key_echo)
	  {
	    dcprnt("\n", stdout);
	    bflush();
	    fflush(stdout);
	  }
	key_mode = False;
#ifdef FLUSH_INPUT		/* disables mouse/file buffered input */
	if (stdin->_cnt > FLUSH_INPUT)
	  stdin->_cnt = 0;
#endif
	return;

      case 'R' & 0x1F:
	if (key_echo)
	  {
	    for (tmp = len_cur; tmp; tmp--)
	      dcprnt("\b \b", stdout);
	    bprintf("%s", key_buff);
	  }
	continue;

      case 'W' & 0x1F:
	while (len_cur && key_buff[len_cur - 1] == ' ')
	  {
	    if (key_echo)
	      dcprnt("\b \b", stdout);
	    key_buff[--len_cur] = '\0';
	  }
	while (len_cur && key_buff[len_cur - 1] != ' ')
	  {
	    if (key_echo)
	      dcprnt("\b \b", stdout);
	    key_buff[--len_cur] = '\0';
	  }
	continue;

      case 'U' & 0x1F:
	if (key_echo)
	  for (tmp = len_cur; tmp; tmp--)
	    dcprnt("\b \b", stdout);
	key_buff[len_cur = 0] = '\0';
	continue;

      case 255:
	/* RFC 854 Telnet IAC sequence handling */
	x = getchar();
	if (x == EOF)
	  {
	    loseme();
	    exit(2);
	  }
	if (x == 250) /* SB subnegotiation: skip until IAC SE (255 240) */
	  {
	    int prev = 0;
	    while ((x = getchar()) != EOF)
	      {
		if (prev == 255 && x == 240)
		  break;
		prev = x;
	      }
	    continue;
	  }
	if (x >= 251 && x <= 254) /* WILL / WONT / DO / DONT + option byte */
	  {
	    (void)getchar();
	    continue;
	  }
	if (x != 255)
	  continue;

      default:
	key_last_cr = 0;
	if (x < 32)
	  continue;

	if (len_cur < len_max)
	  {
	    key_buff[len_cur++] = x;
	    key_buff[len_cur] = '\0';
	    if (key_echo)
	      dcprnt(&key_buff[len_cur-1], stdout);
	  }
	else
	  dcprnt("\a", stdout);
      }
    }
}
