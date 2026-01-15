/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: mime.c
 *  Usage: Functions creating MIME messages
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#define MIME_C

#include "common.h"
#include "mime.h"

/* Type definitions _________________________________________________________ */
typedef LIST_HEADER(MIMEHeader)	lh_MIMEHeader_t;


/* Structures _______________________________________________________________ */
struct MIMEHeader {
  SLIST_LINK(MIMEHeader);
  char *name;
  char *value;
  lh_Txt_t props;
};

struct MIMEPart {
  lh_MIMEHeader_t headers;
  char *data;
};


/* Local functions __________________________________________________________ */
static
char * convert_to_quoted(const char *data, size_t len) {
  char tmpbuf[MAX_LINE_LENGTH], *o = tmpbuf;
  const char *s;
  int col = 0, wl;
  vmString str;

  vmStrInit(&str);
  tmpbuf[0] = '\0';
  for (s = data; len > 0; s++, len--) {
    if (*s == '\r')
      continue;

    if (*s == '\n') {
      if (s > data && (*(s-1) == ' ' || *(s-1) == '\t')) {
	strcpy(o, "=\r\n\r\n");
	col += 5;
      } else {
	strcpy(o, "\r\n");
	col += 2;
      }
      vmStrnCat(&str, tmpbuf, col);
      tmpbuf[0] = '\0';
      o = tmpbuf;
      col = 0;
      continue;
    }

    if (*s == '=' || !isascii(*s) || !isprint(*s))
      o += wl = sprintf(o, "=%02x", (int) (unsigned char) *s);
    else {
      *o++ = *s;
      wl = 1;
    }

    if ((col += wl) > 72) {
      strcpy(o, "=\r\n");
      col += 3;
      vmStrnCat(&str, tmpbuf, col);
      tmpbuf[0] = '\0';
      o = tmpbuf;
      col = 0;
    }
  }
  if (col) {
    strcpy(o, "=\r\n");
    col += 3;
    vmStrnCat(&str, tmpbuf, col);
  }

  return (vmStrGet(&str));
}

static
char * convert_to_base64(const char *data, size_t len) {
  static char chars[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

  char tmpbuf[MAX_LINE_LENGTH], *o = tmpbuf;
  const char *s;
  int c[3], col = 0, pos = 0;
  vmString str;

  vmStrInit(&str);
  tmpbuf[0] = '\0';
  for (s = data; len > 0; s++, len--) {
    c[pos++] = (int) (unsigned char) *s;

    if (pos == 3) {
      sprintf(o, "%c%c%c%c", chars[c[0] >> 2],
	      chars[((c[0] & 0x03) << 4) | ((c[1] & 0xF0) >> 4)],
	      chars[((c[1] & 0x0F) << 2) | ((c[2] & 0xC0) >> 6)],
	      chars[c[2] & 0x3F]);
      pos = 0; col += 4; o += 4;
    }

    if (col >= 72) {
      strcpy(o, "\r\n");
      col += 2;
      vmStrnCat(&str, tmpbuf, col);
      tmpbuf[0] = '\0';
      o = tmpbuf;
      col = 0;
    }
  }

  if (pos) {
    if (pos == 2)
      sprintf(o, "%c%c%c=", chars[c[0] >> 2],
	      chars[((c[0] & 0x03) << 4) | ((c[1] & 0xF0) >> 4)],
	      chars[((c[1] & 0x0F) << 2)]);
    else
      sprintf(o, "%c%c==", chars[c[0] >> 2], chars[((c[0] & 0x03) << 4)]);
    col += 4; o += 4;
  }

  if (col) {
    strcpy(o, "\r\n");
    col += 2;
    vmStrnCat(&str, tmpbuf, col);
  }

  return (vmStrGet(&str));
}


/* Functions ________________________________________________________________ */
MIMEPart * create_mime(void) {
  MIMEPart *part;

  CREATE(part, MIMEPart, 1);
  INIT_LIST_HEADER(part->headers);
  part->data = NULL;
  return (part);
}

MIMEPart * mime_multipart(MIMEPart *master, const char *type, ...) {
  MIMEPart *part;
  vmString str;
  va_list ap;

  char boundary[MAX_INPUT_LENGTH], tmpstr[MAX_INPUT_LENGTH], *s;

  time_t now;
  struct tm *tm_data;

  if (!master || master->data)
    return (NULL);

  now = time(NULL);
  tm_data = localtime(&now);

  sprintf(boundary, "B.%s.%04d%02d%02d%02d%02d%02d.%05d",
	  mud.name, tm_data->tm_year, tm_data->tm_mon, tm_data->tm_mday,
	  tm_data->tm_hour, tm_data->tm_min, tm_data->tm_sec, number(1, 99999));
  sprintf(tmpstr, "boundary=\"%s\"", boundary);

  mime_set_header(master, "Content-Type", type, tmpstr, NULL);

  vmStrInit(&str);
  vmStrCpy(&str, "This is a multi-part message in MIME format.\r\n");

  va_start(ap, type);
  while ((part = va_arg(ap, MIMEPart *))) {
    sprintf(tmpstr, "\r\n--%s\r\n", boundary);
    vmStrCat(&str, tmpstr);
    s = mime_output(part);
    vmStrCat(&str, s);
    free(s);
  }
  va_end(ap);

  sprintf(tmpstr, "\r\n--%s--\r\n", boundary);
  vmStrCat(&str, tmpstr);
  master->data = vmStrGet(&str);

  return (master);
}

void mime_set_header(MIMEPart *part, const char *name, const char *value, ...) {
  MIMEHeader *hdr, *hdr_nxt;
  Txt *prop, *prop_nxt;
  const char *s;
  va_list ap;

  SLIST_FOR_SECURE(part->headers, hdr, hdr_nxt) {
    if (strcmp(hdr->name, name))
      continue;

    SLIST_FOR_SECURE(hdr->props, prop, prop_nxt) {
      SLIST_REMOVE(hdr->props, prop);
      free(prop->data);
      free(prop);
    }

    SLIST_REMOVE(part->headers, hdr);
    free(hdr->name);
    free(hdr->value);
    free(hdr);
  }

  CREATE(hdr, MIMEHeader, 1);
  INIT_LIST_HEADER(hdr->props);
  hdr->name = strdup(name);
  hdr->value = strdup(value);

  va_start(ap, value);
  while ((s = va_arg(ap, const char *))) {
    CREATE(prop, Txt, 1);
    prop->data = strdup(s);
    SLIST_APPEND(hdr->props, prop);
  }
  va_end(ap);

  /*
   * Subject, MIME-Version and others should be added to the top of list,
   * Content-* should be added to the bottom.
   */
  if (!strncmp(name, "Content-", 8))
    SLIST_APPEND(part->headers, hdr);
  else
    SLIST_INSERT(part->headers, hdr);
}

void mime_add_data(MIMEPart *part, enum MM_Enc_types encoding,
		   const char *data, size_t len) {
  int i;

  if (!part || part->data)
    return;

  switch (encoding) {
    case MM_Enc_7bit:
      mime_set_header(part, "Content-Transfer-Encoding", "7bit", NULL);
      part->data = malloc(len + 1);
      memcpy(part->data, data, len);
      part->data[len] = '\0';
      for (i = 0; i < len; i++)
	part->data[i] |= 0x7F;
      break;

    case MM_Enc_8bit:
      mime_set_header(part, "Content-Transfer-Encoding", "8bit", NULL);
      part->data = malloc(len + 1);
      memcpy(part->data, data, len);
      part->data[len] = '\0';
      break;

    case MM_Enc_quoted:
      mime_set_header(part, "Content-Transfer-Encoding", "quoted-printable", NULL);
      part->data = convert_to_quoted(data, len);
      break;

    case MM_Enc_base64:
      mime_set_header(part, "Content-Transfer-Encoding", "base64", NULL);
      part->data = convert_to_base64(data, len);
      break;
  }
}

char * mime_output(MIMEPart *part) {
  MIMEHeader *hdr, *hdr_nxt;
  Txt *prop, *prop_nxt;

  vmString str;
  char tmpbuf[MAX_INPUT_LENGTH];

  vmStrInit(&str);

  SLIST_FOR_SECURE(part->headers, hdr, hdr_nxt) {
    sprintf(tmpbuf, "%s: %s", hdr->name, hdr->value);

    SLIST_FOR_SECURE(hdr->props, prop, prop_nxt) {
      strcat(tmpbuf, ";\r\n ");
      strcat(tmpbuf, prop->data);

      SLIST_REMOVE(hdr->props, prop);
      free(prop->data);
      free(prop);
    }
    strcat(tmpbuf, "\r\n");

    SLIST_REMOVE(part->headers, hdr);
    free(hdr->name);
    free(hdr->value);
    free(hdr);
    vmStrCat(&str, tmpbuf);
  }

  if (part->data) {
    vmStrCat(&str, "\r\n");
    vmStrCat(&str, part->data);
    free(part->data);
  }

  free(part);
  return (vmStrGet(&str));
}
