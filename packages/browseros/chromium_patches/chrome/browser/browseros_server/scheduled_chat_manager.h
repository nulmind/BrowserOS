// Copyright 2024 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_BROWSEROS_SERVER_SCHEDULED_CHAT_MANAGER_H_
#define CHROME_BROWSER_BROWSEROS_SERVER_SCHEDULED_CHAT_MANAGER_H_

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "base/memory/weak_ptr.h"
#include "base/no_destructor.h"
#include "base/time/time.h"
#include "base/timer/timer.h"
#include "base/values.h"

class Profile;

namespace browseros {

// Represents a scheduled chat interaction task
struct ScheduledChatTask {
  std::string id;
  std::string name;
  std::string prompt;
  std::string provider_id;

  // Schedule configuration
  enum class ScheduleType {
    ONCE,      // Run once at specified time
    CRON,      // Recurring with cron expression
  };

  ScheduleType schedule_type;
  std::string cron_expression;  // Cron expression (for CRON type)
  base::Time next_run_time;     // Next scheduled execution time

  // Execution status
  enum class Status {
    PENDING,   // Not yet executed
    RUNNING,   // Currently executing
    SUCCESS,   // Last execution succeeded
    ERROR,     // Last execution failed
  };

  Status status;
  base::Time last_run_time;
  std::string last_result;
  int run_count;

  // Execution options
  bool wait_for_completion;  // Block until response received
  int timeout_ms;            // Timeout in milliseconds (default 300000 = 5 min)
  bool retry_on_error;       // Retry on failure
  int max_retries;           // Maximum retry attempts
  int retry_count;           // Current retry count

  // Timestamps
  base::Time created_at;
  base::Time updated_at;

  ScheduledChatTask();
  ~ScheduledChatTask();

  // Serialization
  base::Value::Dict ToDict() const;
  static std::unique_ptr<ScheduledChatTask> FromDict(
      const base::Value::Dict& dict);
};

// Manages scheduled chat interactions with cron-like functionality
// Supports:
// - One-time scheduled chats
// - Recurring chats with cron expressions
// - Execution tracking to prevent duplicates
// - Persistent storage via Chromium prefs
class ScheduledChatManager {
 public:
  using TaskExecutionCallback = base::OnceCallback<void(
      const std::string& task_id,
      bool success,
      const std::string& result)>;

  using TaskExecutor = base::RepeatingCallback<void(
      const ScheduledChatTask& task,
      TaskExecutionCallback callback)>;

  static ScheduledChatManager* GetInstance();

  ScheduledChatManager(const ScheduledChatManager&) = delete;
  ScheduledChatManager& operator=(const ScheduledChatManager&) = delete;

  // Initialize with profile (for accessing prefs)
  void Initialize(Profile* profile);

  // Shutdown the manager
  void Shutdown();

  // Set the task executor callback (called when a task needs to run)
  void SetTaskExecutor(TaskExecutor executor);

  // Task management
  std::string CreateTask(std::unique_ptr<ScheduledChatTask> task);
  std::unique_ptr<ScheduledChatTask> GetTask(const std::string& task_id);
  std::vector<std::unique_ptr<ScheduledChatTask>> GetAllTasks();
  bool UpdateTask(const std::string& task_id,
                  std::unique_ptr<ScheduledChatTask> task);
  bool DeleteTask(const std::string& task_id);

  // Execution control
  void PauseTask(const std::string& task_id);
  void ResumeTask(const std::string& task_id);
  bool IsTaskRunning(const std::string& task_id);

  // Manual execution
  void ExecuteTaskNow(const std::string& task_id);

 private:
  friend base::NoDestructor<ScheduledChatManager>;

  ScheduledChatManager();
  ~ScheduledChatManager();

  // Load tasks from prefs
  void LoadTasksFromPrefs();

  // Save tasks to prefs
  void SaveTasksToPrefs();

  // Scheduler tick - checks for tasks to run
  void OnSchedulerTick();

  // Execute a task
  void ExecuteTask(const std::string& task_id);

  // Handle task execution completion
  void OnTaskExecutionComplete(const std::string& task_id,
                                bool success,
                                const std::string& result);

  // Calculate next run time based on cron expression
  base::Time CalculateNextRunTime(const ScheduledChatTask& task);

  // Check if a task should run now
  bool ShouldRunTask(const ScheduledChatTask& task);

  Profile* profile_ = nullptr;

  // Map of task ID to task
  std::map<std::string, std::unique_ptr<ScheduledChatTask>> tasks_;

  // Set of currently running task IDs (for duplicate prevention)
  std::set<std::string> running_tasks_;

  // Map of paused task IDs
  std::set<std::string> paused_tasks_;

  // Scheduler timer (checks every minute)
  base::RepeatingTimer scheduler_timer_;

  // Task executor callback
  TaskExecutor task_executor_;

  base::WeakPtrFactory<ScheduledChatManager> weak_factory_{this};
};

}  // namespace browseros

#endif  // CHROME_BROWSER_BROWSEROS_SERVER_SCHEDULED_CHAT_MANAGER_H_
