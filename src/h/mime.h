/* ----------------------------=== VitaliaMUD ===---------------------------- *
 *   File: mime.h
 *  Usage: Header file for functions and structures for MIME messages
 *
 * Part of VitaliaMUD source code, Copyright (C) 2000 - Juliano Ravasi Ferraz
 * Copyright (C) 2000-2002 - Juliano Ravasi Ferraz -= All rights reserved =-
 * -------------------------------------------------------------------------- */

#ifndef MIME_H
#define MIME_H


/* Enums ____________________________________________________________________ */
enum MM_Enc_types {
  MM_Enc_7bit,
  MM_Enc_8bit,
  MM_Enc_quoted,
  MM_Enc_base64
};


/* Type definitions _________________________________________________________ */
typedef struct MIMEHeader	MIMEHeader;
typedef struct MIMEPart		MIMEPart;

/* MIME function prototypes _________________________________________________ */
MIMEPart * create_mime(void);
MIMEPart * mime_multipart(MIMEPart *, const char *, ...);
void mime_set_header(MIMEPart *, const char *, const char *, ...);
void mime_add_data(MIMEPart *, enum MM_Enc_types, const char *, size_t);
char * mime_output(MIMEPart *);

#endif	/* MIME_H */
