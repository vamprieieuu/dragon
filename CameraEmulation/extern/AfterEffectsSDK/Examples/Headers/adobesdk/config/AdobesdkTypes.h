/**************************************************************************
*
* ADOBE CONFIDENTIAL
* ___________________
*
* Copyright 2009 Adobe Systems Incorporated
* All Rights Reserved.
*
* Common types used by Adobe's public SDK interfaces.
**************************************************************************/
#ifndef ADOBESDK_CONFIG_TYPES_H
#define ADOBESDK_CONFIG_TYPES_H

#include <stdint.h>
#include <adobesdk/config/PreConfig.h>

typedef uint16_t ADOBESDK_UTF16Char;
typedef uint8_t ADOBESDK_UTF8Char;
typedef uint8_t ADOBESDK_Boolean;

enum { kAdobesdk_False = 0, kAdobesdk_True = 1 };

typedef ADOBESDK_UTF16Char DRAWBOT_UTF16Char;
typedef ADOBESDK_Boolean DRAWBOT_Boolean;

typedef struct { int64_t opaque[2]; } ADOBESDK_String;

#include <adobesdk/config/PostConfig.h>
#endif
