// Copyright 2024 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_BROWSEROS_SERVER_CRON_PARSER_H_
#define CHROME_BROWSER_BROWSEROS_SERVER_CRON_PARSER_H_

#include <string>
#include <vector>

#include "base/time/time.h"

namespace browseros {

// Parses cron expressions and calculates next execution time
// Supports standard 5-field cron format:
// * * * * *
// | | | | |
// | | | | +---- Day of week (0-6, Sunday = 0)
// | | | +------ Month (1-12)
// | | +-------- Day of month (1-31)
// | +---------- Hour (0-23)
// +------------ Minute (0-59)
//
// Special characters:
// * - Any value
// , - Value list separator (e.g., "1,3,5")
// - - Range of values (e.g., "1-5")
// / - Step values (e.g., "*/5" = every 5 units)
//
// Examples:
// "0 9 * * *"       - Every day at 9:00 AM
// "*/15 * * * *"    - Every 15 minutes
// "0 0 * * 0"       - Every Sunday at midnight
// "0 9-17 * * 1-5"  - Every hour from 9 AM to 5 PM, Monday to Friday
class CronParser {
 public:
  CronParser();
  ~CronParser();

  // Parse a cron expression
  // Returns true if valid, false otherwise
  bool Parse(const std::string& expression);

  // Calculate the next run time from a given time
  base::Time GetNextRunTime(const base::Time& from) const;

  // Check if the expression is valid
  bool IsValid() const { return is_valid_; }

  // Get error message if parsing failed
  const std::string& GetErrorMessage() const { return error_message_; }

 private:
  struct CronField {
    std::vector<int> values;
    bool is_wildcard = false;
  };

  bool ParseField(const std::string& field,
                  int min_value,
                  int max_value,
                  CronField& out_field);
  bool ParseRange(const std::string& range,
                  int min_value,
                  int max_value,
                  std::vector<int>& values);
  bool MatchesField(const CronField& field, int value) const;

  CronField minute_;      // 0-59
  CronField hour_;        // 0-23
  CronField day_of_month_; // 1-31
  CronField month_;       // 1-12
  CronField day_of_week_; // 0-6 (0 = Sunday)

  bool is_valid_ = false;
  std::string error_message_;
};

}  // namespace browseros

#endif  // CHROME_BROWSER_BROWSEROS_SERVER_CRON_PARSER_H_
