#pragma once

#include <ctime>
#include <string>
#include "commondef.h"


namespace DexRobot
{

enum TS_RADIX
{
    SECOND,
    MILLISECOND,
    MICROSECOND,
    NANOSECOND
};

/**
 * @brief current_timestamp  Retrieve current UTC timestamp in microseconds
 * @return A long int value represents microseconds since Epoch
 */
DEXHAND_API int64_t current_timestamp();

/**
 * @brief Convert a timestamp to UTC/local calendar time.
 *
 * The returned pointer refers to a thread-local buffer: concurrent calls on
 * different threads do not interfere, but the pointer is valid only in the
 * calling thread. The function is NOT reentrant - the buffer is overwritten
 * by the next call to the same function on the same thread. Use
 * timestamp_to_utc_tm() / timestamp_to_loc_tm() when multiple values must be
 * kept alive.
 *
 * The default radix matches current_timestamp() (microseconds).
 */
DEXHAND_API std::tm * timestamp_to_utc_datetime(int64_t timestamp, TS_RADIX src_ts_radix=MICROSECOND);
DEXHAND_API std::tm * timestamp_to_loc_datetime(int64_t timestamp, TS_RADIX src_ts_radix=MICROSECOND);

/**
 * @brief Thread-safe, reentrant variants that return the calendar time by value.
 * The default radix matches current_timestamp() (microseconds).
 */
DEXHAND_API std::tm timestamp_to_utc_tm(int64_t timestamp, TS_RADIX src_ts_radix=MICROSECOND);
DEXHAND_API std::tm timestamp_to_loc_tm(int64_t timestamp, TS_RADIX src_ts_radix=MICROSECOND);

/** @brief UTC/local formatted string. Thread-safe. */
DEXHAND_API std::string timestamp_to_utc_string(int64_t timestamp, TS_RADIX src_ts_radix=MICROSECOND);
DEXHAND_API std::string timestamp_to_loc_string(int64_t timestamp, TS_RADIX src_ts_radix=MICROSECOND);

}
