# Scheduled Chat Feature

## Overview

The Scheduled Chat feature allows you to schedule agent/LLM chat interactions to run automatically at specific times or on a recurring basis using cron-like expressions. This is useful for:

- Automating periodic tasks (e.g., daily status checks, weekly reports)
- Scheduling LLM interactions without manual intervention
- Waiting for results before taking further action
- Avoiding duplicate actions when prompting LLM providers

## Architecture

The feature consists of the following components:

1. **ScheduledChatManager** (`scheduled_chat_manager.h/cc`) - Core service managing scheduled tasks
2. **CronParser** (`cron_parser.h/cc`) - Parses and evaluates cron expressions
3. **BrowserOS API Extensions** - JavaScript API for managing scheduled chats
4. **Preferences Storage** - Persistent storage in Chromium prefs

## API Reference

### Creating a Scheduled Chat

```javascript
// Schedule a one-time chat
const result = await chrome.browserOS.createScheduledChat({
  name: "Morning briefing",
  prompt: "Summarize my calendar for today",
  providerId: "provider-uuid-here",
  schedule: {
    type: "once",
    nextRunTime: Date.now() + 3600000  // Run in 1 hour
  },
  options: {
    waitForCompletion: true,
    timeout: 300000,  // 5 minutes
    retryOnError: false,
    maxRetries: 3
  }
});

console.log("Task created:", result.taskId);

// Schedule a recurring chat (cron)
const cronResult = await chrome.browserOS.createScheduledChat({
  name: "Daily standup reminder",
  prompt: "Generate daily standup reminder",
  providerId: "provider-uuid-here",
  schedule: {
    type: "cron",
    expression: "0 9 * * 1-5"  // Every weekday at 9 AM
  }
});
```

### Cron Expression Format

Standard 5-field cron format:
```
* * * * *
│ │ │ │ │
│ │ │ │ └─── Day of week (0-6, Sunday = 0)
│ │ │ └───── Month (1-12)
│ │ └─────── Day of month (1-31)
│ └───────── Hour (0-23)
└─────────── Minute (0-59)
```

**Supported syntax:**
- `*` - Any value
- `,` - Value list (e.g., `1,3,5`)
- `-` - Range (e.g., `1-5`)
- `/` - Step values (e.g., `*/15` = every 15 minutes)

**Examples:**
- `0 9 * * *` - Every day at 9:00 AM
- `*/15 * * * *` - Every 15 minutes
- `0 0 * * 0` - Every Sunday at midnight
- `0 9-17 * * 1-5` - Every hour from 9 AM to 5 PM, Monday to Friday
- `0 */2 * * *` - Every 2 hours

### Listing Scheduled Chats

```javascript
const tasks = await chrome.browserOS.listScheduledChats();
console.log("All scheduled chats:", tasks);
```

### Getting a Specific Scheduled Chat

```javascript
const task = await chrome.browserOS.getScheduledChat({ taskId: "task-uuid" });
console.log("Task details:", task);
```

### Updating a Scheduled Chat

```javascript
await chrome.browserOS.updateScheduledChat({
  taskId: "task-uuid",
  updates: {
    name: "Updated name",
    prompt: "New prompt text",
    schedule: {
      type: "cron",
      expression: "0 10 * * *"  // Change to 10 AM
    }
  }
});
```

### Deleting a Scheduled Chat

```javascript
await chrome.browserOS.deleteScheduledChat({ taskId: "task-uuid" });
```

### Pausing/Resuming a Scheduled Chat

```javascript
// Pause execution (task will not run until resumed)
await chrome.browserOS.pauseScheduledChat({ taskId: "task-uuid" });

// Resume execution
await chrome.browserOS.resumeScheduledChat({ taskId: "task-uuid" });
```

### Executing a Scheduled Chat Immediately

```javascript
// Trigger immediate execution (doesn't affect schedule)
await chrome.browserOS.executeScheduledChatNow({ taskId: "task-uuid" });
```

## Task Structure

Each scheduled chat task has the following structure:

```typescript
interface ScheduledChatTask {
  id: string;
  name: string;
  prompt: string;
  providerId: string;

  schedule: {
    type: "once" | "cron";
    expression?: string;        // For cron type
    nextRun: number;           // Timestamp in milliseconds
  };

  status: {
    status: "pending" | "running" | "success" | "error";
    lastRun: number;           // Timestamp in milliseconds
    lastResult: string;
    runCount: number;
  };

  options: {
    waitForCompletion: boolean;
    timeout: number;           // Milliseconds
    retryOnError: boolean;
    maxRetries: number;
    retryCount: number;
  };

  createdAt: number;           // Timestamp in milliseconds
  updatedAt: number;           // Timestamp in milliseconds
}
```

## Execution Flow

1. **Scheduler Tick**: ScheduledChatManager runs a timer every minute
2. **Task Check**: Checks all tasks to see if they should run
3. **Duplicate Prevention**: Skips tasks already running or paused
4. **Execution**: Calls the task executor callback with the task details
5. **Result Handling**: Updates task status and calculates next run time
6. **Retry Logic**: Optionally retries on error based on task options
7. **Persistence**: Saves updated task state to preferences

## Duplicate Prevention

The system prevents duplicate executions through:

1. **Running Task Tracking**: Tasks currently executing are tracked in-memory
2. **Status Checks**: Tasks with `running` status are skipped
3. **Paused Tasks**: Paused tasks are explicitly excluded from scheduling
4. **Next Run Time**: Only runs if current time >= next scheduled time

## Use Cases

### Example 1: Automated Daily Report

```javascript
await chrome.browserOS.createScheduledChat({
  name: "Daily project report",
  prompt: "Generate a summary of today's project progress",
  providerId: "claude-provider-id",
  schedule: {
    type: "cron",
    expression: "0 18 * * 1-5"  // Weekdays at 6 PM
  },
  options: {
    waitForCompletion: true,
    timeout: 600000,  // 10 minutes
    retryOnError: true,
    maxRetries: 2
  }
});
```

### Example 2: Periodic Health Check

```javascript
await chrome.browserOS.createScheduledChat({
  name: "System health check",
  prompt: "Check system status and report any issues",
  providerId: "gpt-provider-id",
  schedule: {
    type: "cron",
    expression: "*/30 * * * *"  // Every 30 minutes
  },
  options: {
    waitForCompletion: false,  // Fire and forget
    timeout: 60000,            // 1 minute
    retryOnError: false
  }
});
```

### Example 3: One-Time Scheduled Task

```javascript
// Schedule a task to run at a specific time
const runTime = new Date("2025-11-11T14:00:00Z").getTime();

await chrome.browserOS.createScheduledChat({
  name: "Meeting preparation",
  prompt: "Prepare agenda for the 2 PM meeting",
  providerId: "claude-provider-id",
  schedule: {
    type: "once",
    nextRunTime: runTime
  }
});
```

## Storage and Persistence

- Tasks are stored in Chromium profile preferences: `browseros.scheduled_chats`
- Storage format: JSON dictionary with task ID as key
- Automatic save on task creation, update, or status change
- Tasks are loaded on browser startup and manager initialization

## Implementation Details

### Files

- `scheduled_chat_manager.h/cc` - Main scheduling service
- `cron_parser.h/cc` - Cron expression parser
- `browseros_server_prefs.h/cc` - Preference key definitions
- `browser_os_api.h/cc` - Extension API endpoints
- `BUILD.gn` - Build configuration

### Key Classes

- `ScheduledChatManager` - Singleton manager for all scheduled tasks
- `ScheduledChatTask` - Task data structure with serialization
- `CronParser` - Cron expression parser and evaluator

### Threading

- Scheduler runs on UI thread with `base::RepeatingTimer`
- Tick interval: 1 minute
- Task execution happens via callback (can be async)

## Limitations

- Minimum scheduling granularity: 1 minute
- Tasks are not executed while browser is closed
- Missed tasks during downtime are not retroactively executed
- Maximum cron lookahead: 1 year

## Future Enhancements

Potential improvements:
- Web-based UI for managing scheduled chats
- Notifications on task completion/failure
- Task execution history and logs
- Import/export of scheduled tasks
- Task dependencies and chaining
- Background execution via service workers
