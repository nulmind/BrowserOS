// Copyright 2024 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/browseros_server/cron_parser.h"

#include <algorithm>
#include <sstream>

#include "base/strings/string_number_conversions.h"
#include "base/strings/string_split.h"
#include "base/strings/string_util.h"
#include "base/time/time.h"

namespace browseros {

CronParser::CronParser() = default;
CronParser::~CronParser() = default;

bool CronParser::Parse(const std::string& expression) {
  is_valid_ = false;
  error_message_.clear();

  // Split expression into fields
  std::vector<std::string> fields = base::SplitString(
      expression, " ", base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY);

  if (fields.size() != 5) {
    error_message_ = "Invalid cron expression: expected 5 fields, got " +
                     base::NumberToString(fields.size());
    return false;
  }

  // Parse each field
  if (!ParseField(fields[0], 0, 59, minute_)) {
    error_message_ = "Invalid minute field: " + fields[0];
    return false;
  }

  if (!ParseField(fields[1], 0, 23, hour_)) {
    error_message_ = "Invalid hour field: " + fields[1];
    return false;
  }

  if (!ParseField(fields[2], 1, 31, day_of_month_)) {
    error_message_ = "Invalid day of month field: " + fields[2];
    return false;
  }

  if (!ParseField(fields[3], 1, 12, month_)) {
    error_message_ = "Invalid month field: " + fields[3];
    return false;
  }

  if (!ParseField(fields[4], 0, 6, day_of_week_)) {
    error_message_ = "Invalid day of week field: " + fields[4];
    return false;
  }

  is_valid_ = true;
  return true;
}

bool CronParser::ParseField(const std::string& field,
                             int min_value,
                             int max_value,
                             CronField& out_field) {
  out_field.values.clear();
  out_field.is_wildcard = false;

  // Handle wildcard
  if (field == "*") {
    out_field.is_wildcard = true;
    return true;
  }

  // Handle step values (e.g., "*/5")
  if (field.find('/') != std::string::npos) {
    std::vector<std::string> parts = base::SplitString(
        field, "/", base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY);

    if (parts.size() != 2) {
      return false;
    }

    int step;
    if (!base::StringToInt(parts[1], &step) || step <= 0) {
      return false;
    }

    if (parts[0] == "*") {
      // Generate values with step
      for (int i = min_value; i <= max_value; i += step) {
        out_field.values.push_back(i);
      }
      return true;
    }
  }

  // Handle comma-separated values (e.g., "1,3,5")
  std::vector<std::string> parts = base::SplitString(
      field, ",", base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY);

  for (const auto& part : parts) {
    if (!ParseRange(part, min_value, max_value, out_field.values)) {
      return false;
    }
  }

  // Sort and remove duplicates
  std::sort(out_field.values.begin(), out_field.values.end());
  out_field.values.erase(
      std::unique(out_field.values.begin(), out_field.values.end()),
      out_field.values.end());

  return !out_field.values.empty();
}

bool CronParser::ParseRange(const std::string& range,
                             int min_value,
                             int max_value,
                             std::vector<int>& values) {
  // Handle range (e.g., "1-5")
  if (range.find('-') != std::string::npos) {
    std::vector<std::string> parts = base::SplitString(
        range, "-", base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY);

    if (parts.size() != 2) {
      return false;
    }

    int start, end;
    if (!base::StringToInt(parts[0], &start) ||
        !base::StringToInt(parts[1], &end)) {
      return false;
    }

    if (start < min_value || start > max_value ||
        end < min_value || end > max_value || start > end) {
      return false;
    }

    for (int i = start; i <= end; ++i) {
      values.push_back(i);
    }
    return true;
  }

  // Handle single value
  int value;
  if (!base::StringToInt(range, &value)) {
    return false;
  }

  if (value < min_value || value > max_value) {
    return false;
  }

  values.push_back(value);
  return true;
}

bool CronParser::MatchesField(const CronField& field, int value) const {
  if (field.is_wildcard) {
    return true;
  }

  return std::find(field.values.begin(), field.values.end(), value) !=
         field.values.end();
}

base::Time CronParser::GetNextRunTime(const base::Time& from) const {
  if (!is_valid_) {
    return base::Time();
  }

  base::Time::Exploded exploded;
  from.LocalExplode(&exploded);

  // Start from the next minute
  exploded.second = 0;
  exploded.millisecond = 0;
  exploded.minute += 1;

  // Normalize time (handle overflow)
  base::Time current;
  if (!base::Time::FromLocalExploded(exploded, &current)) {
    return base::Time();
  }

  // Try to find a matching time in the next year
  const int kMaxIterations = 366 * 24 * 60; // One year worth of minutes
  for (int i = 0; i < kMaxIterations; ++i) {
    current.LocalExplode(&exploded);

    // Check if this time matches the cron expression
    if (MatchesField(minute_, exploded.minute) &&
        MatchesField(hour_, exploded.hour) &&
        MatchesField(day_of_month_, exploded.day_of_month) &&
        MatchesField(month_, exploded.month) &&
        MatchesField(day_of_week_, exploded.day_of_week)) {
      return current;
    }

    // Move to next minute
    current += base::Minutes(1);
  }

  // Could not find a matching time
  return base::Time();
}

}  // namespace browseros
