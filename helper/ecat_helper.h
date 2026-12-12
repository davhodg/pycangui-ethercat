/*!
    \file   ecat_helper.h
    \brief  The protocol: one request line in, one answer out.

    Everything the plugin can ask of the helper is handled here, and only here,
    with no socket and no thread: a line goes in and an answer comes out, so the
    whole protocol is tested by feeding it lines. docs/PROTOCOL.md describes it.

    \author davhodg
    \copyright Copyright (C) 2026 davhodg

    This program is free software: you can redistribute it and/or modify it
    under the terms of the GNU General Public License as published by the Free
    Software Foundation, either version 3 of the License, or (at your option)
    any later version.

    This program is distributed in the hope that it will be useful, but WITHOUT
    ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
    FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
    more details.

    You should have received a copy of the GNU General Public License along
    with this program. If not, see <https://www.gnu.org/licenses/>.

    SPDX-License-Identifier: GPL-3.0-or-later
*/

#ifndef ECAT_HELPER_H
#define ECAT_HELPER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ecat_cycle.h"
#include "ecat_json.h"
#include "ecat_port.h"

/*============================================================================*/
/*! \name Defines */
/*============================================================================*/
/*!@{*/

#define ECAT_HELPER_PROTOCOL        ( 2U )      /*!< The protocol version this helper speaks */
#define ECAT_HELPER_TOKEN_LEN       ( 64U )     /*!< Longest token, without its terminator */
#define ECAT_HELPER_DATA_LEN        ( ( ECAT_JSON_TEXT_LEN - 1U ) / 2U )   /*!< Longest SDO value, in bytes: what fits a request as hex */
#define ECAT_HELPER_STATE_TIMEOUT_MS ( 2000U )  /*!< How long a state change is waited for, unless the request says */
#define ECAT_HELPER_MAX_ENTRIES     ( 512U )    /*!< Most PDO entries listed, over all slaves */
#define ECAT_HELPER_MAX_UNREAD      ( 32U )     /*!< Most PDO assignments listed as not read, over all slaves */

/*!@}*/

/*============================================================================*/
/*! \name Types */
/*============================================================================*/
/*!@{*/

/*! One object in the process data: where its bits are. */
typedef struct
{
    uint16_t slave;     /*!< The slave's position */
    uint16_t index;     /*!< The object's index */
    uint8_t  sub;       /*!< Its sub-index */
    uint8_t  bits;      /*!< How many bits it has */
    bool     out;       /*!< true for an output (RxPDO), false for an input (TxPDO) */
    uint32_t bit;       /*!< Its first bit, counted from the first bit of the outputs or of the inputs */
} ECAT_HELPER_ENTRY_T;

/*! A PDO assignment that could not be read: the object the reading stopped at, and why. */
typedef struct
{
    uint16_t slave;     /*!< The slave's position */
    bool     out;       /*!< true for its outputs (0x1C12), false for its inputs (0x1C13) */
    uint16_t index;     /*!< The object that could not be read */
    uint8_t  sub;       /*!< Its sub-index */
    uint32_t abort;     /*!< The SDO abort code; 0 when it failed another way: no answer, or a value out of range */
} ECAT_HELPER_UNREAD_T;

/*! The helper's state between requests. */
typedef struct
{
    ECAT_PORT_CTX_T*     port_p;                            /*!< The master */
    char                 token[ECAT_HELPER_TOKEN_LEN + 1U]; /*!< What the hello must say: pycangui gave it on stdin */
    bool                 hello;                             /*!< The hello has been answered: other requests are taken */
    bool                 refused;                           /*!< A hello came with the wrong token: drop the connection */
    ECAT_JSON_OBJ_T      request;                           /*!< The request being handled */
    uint8_t              data[ECAT_HELPER_DATA_LEN];        /*!< An SDO value on its way through */
    ECAT_PORT_ADAPTER_T  adapters[ECAT_PORT_MAX_ADAPTERS];  /*!< The adapters, while they are listed */
    bool                 mapped;                            /*!< The process data is mapped and cycling */
    ECAT_HELPER_ENTRY_T  entries[ECAT_HELPER_MAX_ENTRIES];  /*!< The PDO entries the map found */
    size_t               entry_count;                       /*!< How many */
    ECAT_HELPER_UNREAD_T unread[ECAT_HELPER_MAX_UNREAD];    /*!< The PDO assignments the map could not read */
    size_t               unread_count;                      /*!< How many */
    ECAT_CYCLE_SNAP_T    snap;                              /*!< The cycle, copied for an answer */
} ECAT_HELPER_CTX_T;

/*!@}*/

/*============================================================================*/
/*! \name Public functions */
/*============================================================================*/
/*!@{*/

/*----------------------------------------------------------------------------*/
/*!
    \brief  Set up a helper over a master, waiting for its hello; stops a cycle left running.

    \param  ctx_p   The helper.
    \param  port_p  The master it works.
    \param  token   What the hello must say, up to ECAT_HELPER_TOKEN_LEN characters; a
                    longer one is cut, and an empty one is never matched.

    \return None.
*/
void ecat_helper_init( ECAT_HELPER_CTX_T* const ctx_p, ECAT_PORT_CTX_T* const port_p, char const token[] );

/*----------------------------------------------------------------------------*/
/*!
    \brief  Whether a hello with the right token has been answered.

    \param  ctx_p   The helper.

    \return true once the connection is the one pycangui made.
*/
bool ecat_helper_greeted( ECAT_HELPER_CTX_T const* const ctx_p );

/*----------------------------------------------------------------------------*/
/*!
    \brief  Whether a hello came with the wrong token, so the connection is to be dropped.

    \param  ctx_p   The helper.

    \return true when it is not pycangui's.
*/
bool ecat_helper_refused( ECAT_HELPER_CTX_T const* const ctx_p );

/*----------------------------------------------------------------------------*/
/*!
    \brief  Handle one request line.

    \param  ctx_p   The helper.
    \param  line    The line, without its newline.
    \param  len     How long it is.
    \param  out_p   Filled with the answer, one JSON object without a newline.

    \return None.
*/
void ecat_helper_handle( ECAT_HELPER_CTX_T* const ctx_p,
                         char const line[],
                         size_t const len,
                         ECAT_JSON_OUT_T* const out_p );

/*----------------------------------------------------------------------------*/
/*!
    \brief  The answer to a line too long to read, which has no id to answer with.

    \param  out_p   Filled with the answer.

    \return None.
*/
void ecat_helper_too_long( ECAT_JSON_OUT_T* const out_p );

/*!@}*/

#endif /* #ifndef ECAT_HELPER_H */

/*============================================================================*/
