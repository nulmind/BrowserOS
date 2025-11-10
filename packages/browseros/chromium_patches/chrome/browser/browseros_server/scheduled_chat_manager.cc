// Copyright 2024 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/browseros_server/scheduled_chat_manager.h"

#include "base/guid.h"
#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/logging.h"
#include "base/strings/string_number_conversions.h"
#include "chrome/browser/browseros_server/browseros_server_prefs.h"
#include "chrome/browser/browseros_server/cron_parser.h"
#include "chrome/browser/profiles/profile.h"
#include "components/prefs/pref_service.h"

namespace browseros {

namespace {

constexpr base::TimeDelta kSchedulerTickInterval = base::Minutes(1);

}  // namespace

// ScheduledChatTask implementation
ScheduledChatTask::ScheduledChatTask()
    : schedule_type(ScheduleType::ONCE),
      status(Status::PENDING),
      run_count(0),
      wait_for_completion(true),
      timeout_ms(300000),  // 5 minutes default
      retry_on_error(false),
      max_retries(3),
      retry_count(0),
      created_at(base::Time::Now()),
      updated_at(base::Time::Now()) {}

ScheduledChatTask::~ScheduledChatTask() = default;

base::Value::Dict ScheduledChatTask::ToDict() const {
  base::Value::Dict dict;

  dict.Set("id", id);
  dict.Set("name", name);
  dict.Set("prompt", prompt);
  dict.Set("providerId", provider_id);

  // Schedule
  base::Value::Dict schedule_dict;
  schedule_dict.Set("type", schedule_type == ScheduleType::ONCE ? "once" : "cron");
  schedule_dict.Set("expression", cron_expression);
  schedule_dict.Set("nextRun", next_run_time.InMillisecondsSinceUnixEpoch());
  dict.Set("schedule", std::move(schedule_dict));

  // Status
  base::Value::Dict status_dict;
  std::string status_str;
  switch (status) {
    case Status::PENDING:
      status_str = "pending";
      break;
    case Status::RUNNING:
      status_str = "running";
      break;
    case Status::SUCCESS:
      status_str = "success";
      break;
    case Status::ERROR:
      status_str = "error";
      break;
  }
  status_dict.Set("status", status_str);
  status_dict.Set("lastRun", last_run_time.InMillisecondsSinceUnixEpoch());
  status_dict.Set("lastResult", last_result);
  status_dict.Set("runCount", run_count);
  dict.Set("status", std::move(status_dict));

  // Options
  base::Value::Dict options_dict;
  options_dict.Set("waitForCompletion", wait_for_completion);
  options_dict.Set("timeout", timeout_ms);
  options_dict.Set("retryOnError", retry_on_error);
  options_dict.Set("maxRetries", max_retries);
  options_dict.Set("retryCount", retry_count);
  dict.Set("options", std::move(options_dict));

  // Timestamps
  dict.Set("createdAt", created_at.InMillisecondsSinceUnixEpoch());
  dict.Set("updatedAt", updated_at.InMillisecondsSinceUnixEpoch());

  return dict;
}

std::unique_ptr<ScheduledChatTask> ScheduledChatTask::FromDict(
    const base::Value::Dict& dict) {
  auto task = std::make_unique<ScheduledChatTask>();

  // Required fields
  const std::string* id = dict.FindString("id");
  const std::string* name = dict.FindString("name");
  const std::string* prompt = dict.FindString("prompt");
  const std::string* provider_id = dict.FindString("providerId");

  if (!id || !name || !prompt || !provider_id) {
    return nullptr;
  }

  task->id = *id;
  task->name = *name;
  task->prompt = *prompt;
  task->provider_id = *provider_id;

  // Schedule
  const base::Value::Dict* schedule_dict = dict.FindDict("schedule");
  if (schedule_dict) {
    const std::string* type = schedule_dict->FindString("type");
    if (type) {
      task->schedule_type = (*type == "once") ? ScheduleType::ONCE : ScheduleType::CRON;
    }

    const std::string* expression = schedule_dict->FindString("expression");
    if (expression) {
      task->cron_expression = *expression;
    }

    std::optional<double> next_run = schedule_dict->FindDouble("nextRun");
    if (next_run) {
      task->next_run_time = base::Time::FromMillisecondsSinceUnixEpoch(*next_run);
    }
  }

  // Status
  const base::Value::Dict* status_dict = dict.FindDict("status");
  if (status_dict) {
    const std::string* status_str = status_dict->FindString("status");
    if (status_str) {
      if (*status_str == "pending") {
        task->status = Status::PENDING;
      } else if (*status_str == "running") {
        task->status = Status::RUNNING;
      } else if (*status_str == "success") {
        task->status = Status::SUCCESS;
      } else if (*status_str == "error") {
        task->status = Status::ERROR;
      }
    }

    std::optional<double> last_run = status_dict->FindDouble("lastRun");
    if (last_run) {
      task->last_run_time = base::Time::FromMillisecondsSinceUnixEpoch(*last_run);
    }

    const std::string* last_result = status_dict->FindString("lastResult");
    if (last_result) {
      task->last_result = *last_result;
    }

    std::optional<int> run_count = status_dict->FindInt("runCount");
    if (run_count) {
      task->run_count = *run_count;
    }
  }

  // Options
  const base::Value::Dict* options_dict = dict.FindDict("options");
  if (options_dict) {
    std::optional<bool> wait = options_dict->FindBool("waitForCompletion");
    if (wait) {
      task->wait_for_completion = *wait;
    }

    std::optional<int> timeout = options_dict->FindInt("timeout");
    if (timeout) {
      task->timeout_ms = *timeout;
    }

    std::optional<bool> retry = options_dict->FindBool("retryOnError");
    if (retry) {
      task->retry_on_error = *retry;
    }

    std::optional<int> max_retries = options_dict->FindInt("maxRetries");
    if (max_retries) {
      task->max_retries = *max_retries;
    }

    std::optional<int> retry_count = options_dict->FindInt("retryCount");
    if (retry_count) {
      task->retry_count = *retry_count;
    }
  }

  // Timestamps
  std::optional<double> created_at = dict.FindDouble("createdAt");
  if (created_at) {
    task->created_at = base::Time::FromMillisecondsSinceUnixEpoch(*created_at);
  }

  std::optional<double> updated_at = dict.FindDouble("updatedAt");
  if (updated_at) {
    task->updated_at = base::Time::FromMillisecondsSinceUnixEpoch(*updated_at);
  }

  return task;
}

// ScheduledChatManager implementation
ScheduledChatManager::ScheduledChatManager() = default;
ScheduledChatManager::~ScheduledChatManager() = default;

// static
ScheduledChatManager* ScheduledChatManager::GetInstance() {
  static base::NoDestructor<ScheduledChatManager> instance;
  return instance.get();
}

void ScheduledChatManager::Initialize(Profile* profile) {
  profile_ = profile;
  LoadTasksFromPrefs();

  // Start scheduler timer
  scheduler_timer_.Start(FROM_HERE, kSchedulerTickInterval, this,
                          &ScheduledChatManager::OnSchedulerTick);

  LOG(INFO) << "ScheduledChatManager initialized with "
            << tasks_.size() << " tasks";
}

void ScheduledChatManager::Shutdown() {
  scheduler_timer_.Stop();
  SaveTasksToPrefs();
  tasks_.clear();
  running_tasks_.clear();
  paused_tasks_.clear();
  profile_ = nullptr;
}

void ScheduledChatManager::SetTaskExecutor(TaskExecutor executor) {
  task_executor_ = std::move(executor);
}

std::string ScheduledChatManager::CreateTask(
    std::unique_ptr<ScheduledChatTask> task) {
  if (!profile_) {
    LOG(ERROR) << "Cannot create task: manager not initialized";
    return std::string();
  }

  // Generate ID if not provided
  if (task->id.empty()) {
    task->id = base::GenerateGUID();
  }

  // Validate task
  if (task->name.empty() || task->prompt.empty() || task->provider_id.empty()) {
    LOG(ERROR) << "Cannot create task: missing required fields";
    return std::string();
  }

  // Calculate next run time if not set
  if (task->next_run_time.is_null()) {
    task->next_run_time = CalculateNextRunTime(*task);
  }

  std::string task_id = task->id;
  tasks_[task_id] = std::move(task);

  SaveTasksToPrefs();

  LOG(INFO) << "Created scheduled chat task: " << task_id;
  return task_id;
}

std::unique_ptr<ScheduledChatTask> ScheduledChatManager::GetTask(
    const std::string& task_id) {
  auto it = tasks_.find(task_id);
  if (it == tasks_.end()) {
    return nullptr;
  }

  // Create a copy of the task
  auto dict = it->second->ToDict();
  return ScheduledChatTask::FromDict(dict);
}

std::vector<std::unique_ptr<ScheduledChatTask>>
ScheduledChatManager::GetAllTasks() {
  std::vector<std::unique_ptr<ScheduledChatTask>> result;
  for (const auto& [id, task] : tasks_) {
    auto dict = task->ToDict();
    auto task_copy = ScheduledChatTask::FromDict(dict);
    if (task_copy) {
      result.push_back(std::move(task_copy));
    }
  }
  return result;
}

bool ScheduledChatManager::UpdateTask(
    const std::string& task_id,
    std::unique_ptr<ScheduledChatTask> task) {
  auto it = tasks_.find(task_id);
  if (it == tasks_.end()) {
    LOG(ERROR) << "Cannot update task: task not found: " << task_id;
    return false;
  }

  task->id = task_id;
  task->updated_at = base::Time::Now();

  // Recalculate next run time if schedule changed
  if (task->schedule_type == ScheduledChatTask::ScheduleType::CRON) {
    task->next_run_time = CalculateNextRunTime(*task);
  }

  tasks_[task_id] = std::move(task);
  SaveTasksToPrefs();

  LOG(INFO) << "Updated scheduled chat task: " << task_id;
  return true;
}

bool ScheduledChatManager::DeleteTask(const std::string& task_id) {
  auto it = tasks_.find(task_id);
  if (it == tasks_.end()) {
    return false;
  }

  tasks_.erase(it);
  running_tasks_.erase(task_id);
  paused_tasks_.erase(task_id);

  SaveTasksToPrefs();

  LOG(INFO) << "Deleted scheduled chat task: " << task_id;
  return true;
}

void ScheduledChatManager::PauseTask(const std::string& task_id) {
  paused_tasks_.insert(task_id);
  LOG(INFO) << "Paused scheduled chat task: " << task_id;
}

void ScheduledChatManager::ResumeTask(const std::string& task_id) {
  paused_tasks_.erase(task_id);
  LOG(INFO) << "Resumed scheduled chat task: " << task_id;
}

bool ScheduledChatManager::IsTaskRunning(const std::string& task_id) {
  return running_tasks_.find(task_id) != running_tasks_.end();
}

void ScheduledChatManager::ExecuteTaskNow(const std::string& task_id) {
  ExecuteTask(task_id);
}

void ScheduledChatManager::LoadTasksFromPrefs() {
  if (!profile_) {
    return;
  }

  PrefService* prefs = profile_->GetPrefs();
  const base::Value::Dict& tasks_dict =
      prefs->GetDict(browseros_server::kScheduledChats);

  for (const auto [task_id, task_value] : tasks_dict) {
    if (!task_value.is_dict()) {
      continue;
    }

    auto task = ScheduledChatTask::FromDict(task_value.GetDict());
    if (task) {
      tasks_[task_id] = std::move(task);
    }
  }

  LOG(INFO) << "Loaded " << tasks_.size() << " scheduled chat tasks from prefs";
}

void ScheduledChatManager::SaveTasksToPrefs() {
  if (!profile_) {
    return;
  }

  base::Value::Dict tasks_dict;
  for (const auto& [task_id, task] : tasks_) {
    tasks_dict.Set(task_id, task->ToDict());
  }

  PrefService* prefs = profile_->GetPrefs();
  prefs->SetDict(browseros_server::kScheduledChats, std::move(tasks_dict));
}

void ScheduledChatManager::OnSchedulerTick() {
  base::Time now = base::Time::Now();

  for (const auto& [task_id, task] : tasks_) {
    // Skip if task is paused or already running
    if (paused_tasks_.find(task_id) != paused_tasks_.end()) {
      continue;
    }

    if (running_tasks_.find(task_id) != running_tasks_.end()) {
      continue;
    }

    // Check if task should run
    if (ShouldRunTask(*task)) {
      ExecuteTask(task_id);
    }
  }
}

void ScheduledChatManager::ExecuteTask(const std::string& task_id) {
  auto it = tasks_.find(task_id);
  if (it == tasks_.end()) {
    LOG(ERROR) << "Cannot execute task: task not found: " << task_id;
    return;
  }

  ScheduledChatTask* task = it->second.get();

  // Check if already running
  if (running_tasks_.find(task_id) != running_tasks_.end()) {
    LOG(WARNING) << "Task already running, skipping: " << task_id;
    return;
  }

  // Mark as running
  running_tasks_.insert(task_id);
  task->status = ScheduledChatTask::Status::RUNNING;
  task->last_run_time = base::Time::Now();
  task->updated_at = base::Time::Now();

  LOG(INFO) << "Executing scheduled chat task: " << task_id
            << " (name: " << task->name << ")";

  // Execute via callback
  if (task_executor_) {
    task_executor_.Run(
        *task,
        base::BindOnce(&ScheduledChatManager::OnTaskExecutionComplete,
                       weak_factory_.GetWeakPtr(), task_id));
  } else {
    LOG(ERROR) << "No task executor set, cannot execute task: " << task_id;
    OnTaskExecutionComplete(task_id, false, "No task executor configured");
  }
}

void ScheduledChatManager::OnTaskExecutionComplete(const std::string& task_id,
                                                    bool success,
                                                    const std::string& result) {
  auto it = tasks_.find(task_id);
  if (it == tasks_.end()) {
    return;
  }

  ScheduledChatTask* task = it->second.get();

  // Remove from running set
  running_tasks_.erase(task_id);

  // Update status
  task->status = success ? ScheduledChatTask::Status::SUCCESS
                         : ScheduledChatTask::Status::ERROR;
  task->last_result = result;
  task->run_count++;
  task->updated_at = base::Time::Now();

  LOG(INFO) << "Task execution completed: " << task_id
            << " (success: " << success << ")";

  // Handle retry on error
  if (!success && task->retry_on_error &&
      task->retry_count < task->max_retries) {
    task->retry_count++;
    LOG(INFO) << "Retrying task: " << task_id
              << " (attempt " << task->retry_count << "/" << task->max_retries << ")";
    ExecuteTask(task_id);
    return;
  }

  // Reset retry count on success
  if (success) {
    task->retry_count = 0;
  }

  // Calculate next run time for recurring tasks
  if (task->schedule_type == ScheduledChatTask::ScheduleType::CRON) {
    task->next_run_time = CalculateNextRunTime(*task);
    LOG(INFO) << "Next run time for task " << task_id << ": "
              << task->next_run_time;
  } else {
    // One-time task, mark as complete
    LOG(INFO) << "One-time task completed: " << task_id;
  }

  SaveTasksToPrefs();
}

base::Time ScheduledChatManager::CalculateNextRunTime(
    const ScheduledChatTask& task) {
  if (task.schedule_type == ScheduledChatTask::ScheduleType::ONCE) {
    return task.next_run_time;
  }

  // Parse cron expression
  CronParser parser;
  if (!parser.Parse(task.cron_expression)) {
    LOG(ERROR) << "Invalid cron expression: " << task.cron_expression
               << " - " << parser.GetErrorMessage();
    return base::Time();
  }

  base::Time from = task.last_run_time.is_null() ? base::Time::Now()
                                                  : task.last_run_time;
  return parser.GetNextRunTime(from);
}

bool ScheduledChatManager::ShouldRunTask(const ScheduledChatTask& task) {
  if (task.next_run_time.is_null()) {
    return false;
  }

  base::Time now = base::Time::Now();
  return now >= task.next_run_time;
}

}  // namespace browseros
