# Scheduled Chats Feature - Integration Guide

## Overview

This document provides a complete guide for integrating the Scheduled Chats feature into BrowserOS. The feature allows users to schedule agent/LLM chat interactions to run automatically using cron-like expressions or simple presets.

## Feature Summary

✅ **Backend**: Complete scheduling service with cron parser
✅ **API**: 8 BrowserOS extension API endpoints
✅ **UI**: User-friendly settings component with convenient buttons
✅ **Documentation**: Comprehensive README files

## Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                     Settings UI                             │
│  - Schedule Chat button                                     │
│  - Visual cards for each scheduled chat                     │
│  - Quick action buttons (Run, Pause, Edit, Delete)          │
│  - Dialog with preset schedules                             │
└─────────────────────────────────────────────────────────────┘
                            ↓
┌─────────────────────────────────────────────────────────────┐
│                  BrowserOS Extension API                     │
│  - createScheduledChat()                                    │
│  - listScheduledChats(), getScheduledChat()                 │
│  - updateScheduledChat(), deleteScheduledChat()             │
│  - pauseScheduledChat(), resumeScheduledChat()              │
│  - executeScheduledChatNow()                                │
└─────────────────────────────────────────────────────────────┘
                            ↓
┌─────────────────────────────────────────────────────────────┐
│                  ScheduledChatManager                        │
│  - Singleton service managing all scheduled tasks           │
│  - Timer-based scheduler (1-minute ticks)                   │
│  - Execution tracking & duplicate prevention                │
│  - Persistence via Chromium prefs                           │
└─────────────────────────────────────────────────────────────┘
                            ↓
┌─────────────────────────────────────────────────────────────┐
│                      CronParser                              │
│  - Parse 5-field cron expressions                           │
│  - Calculate next run times                                 │
│  - Support *, ,, -, / operators                             │
└─────────────────────────────────────────────────────────────┘
```

## Files Added/Modified

### Backend Components

#### New Files:
- `chrome/browser/browseros_server/scheduled_chat_manager.h` (170 lines)
- `chrome/browser/browseros_server/scheduled_chat_manager.cc` (520 lines)
- `chrome/browser/browseros_server/cron_parser.h` (80 lines)
- `chrome/browser/browseros_server/cron_parser.cc` (210 lines)
- `chrome/browser/browseros_server/SCHEDULED_CHATS_README.md` (430 lines)

#### Modified Files:
- `chrome/browser/browseros_server/browseros_server_prefs.h` - Added `kScheduledChats` preference
- `chrome/browser/browseros_server/browseros_server_prefs.cc` - Added `RegisterProfilePrefs()`
- `chrome/browser/browseros_server/BUILD.gn` - Added new source files
- `chrome/browser/extensions/api/browser_os/browser_os_api.h` - Added 8 API function declarations
- `chrome/browser/extensions/api/browser_os/browser_os_api.cc` - Added API implementations

### Frontend Components

#### New Files:
- `chrome/browser/resources/settings/nxtscape_page/scheduled_chats_section.ts` (540 lines)
- `chrome/browser/resources/settings/nxtscape_page/scheduled_chats_section.html` (480 lines)
- `chrome/browser/resources/settings/nxtscape_page/SCHEDULED_CHATS_UI_README.md` (200 lines)

## Integration Steps

### Step 1: Build the Backend

The backend components are already included in the build via `BUILD.gn`:

```gn
source_set("browseros_server") {
  sources = [
    "browseros_server_manager.cc",
    "browseros_server_manager.h",
    "browseros_server_prefs.cc",
    "browseros_server_prefs.h",
    "cron_parser.cc",
    "cron_parser.h",
    "scheduled_chat_manager.cc",
    "scheduled_chat_manager.h",
  ]
  # ...
}
```

### Step 2: Initialize ScheduledChatManager

Add initialization code where BrowserOS server components are initialized:

```cpp
#include "chrome/browser/browseros_server/scheduled_chat_manager.h"

// During browser startup or profile initialization:
Profile* profile = ...; // Get profile instance

browseros::ScheduledChatManager* manager =
    browseros::ScheduledChatManager::GetInstance();
manager->Initialize(profile);

// Set task executor callback
manager->SetTaskExecutor(
    base::BindRepeating(&ExecuteScheduledChatTask));
```

### Step 3: Implement Task Executor

The task executor is a callback that actually executes the chat:

```cpp
void ExecuteScheduledChatTask(
    const browseros::ScheduledChatTask& task,
    browseros::ScheduledChatManager::TaskExecutionCallback callback) {

  // 1. Get the provider from task.provider_id
  // 2. Send the prompt (task.prompt) to the LLM API
  // 3. Wait for response (if task.wait_for_completion is true)
  // 4. Call the callback with results

  // Example:
  SendPromptToProvider(
      task.provider_id,
      task.prompt,
      base::BindOnce(
          [](TaskExecutionCallback callback, bool success, std::string result) {
            std::move(callback).Run(success, result);
          },
          std::move(callback)));
}
```

### Step 4: Register Preferences

Ensure preferences are registered:

```cpp
// In browser prefs registration:
#include "chrome/browser/browseros_server/browseros_server_prefs.h"

// For profile prefs:
void RegisterProfilePrefs(PrefRegistrySimple* registry) {
  browseros_server::RegisterProfilePrefs(registry);
  // ... other profile prefs
}

// For local state prefs:
void RegisterLocalStatePrefs(PrefRegistrySimple* registry) {
  browseros_server::RegisterLocalStatePrefs(registry);
  // ... other local state prefs
}
```

### Step 5: Add UI to Settings Page

The UI component is self-contained. To add it to the settings page:

**Option A: Add as a new section in nxtscape_page.html**

```html
<!-- In nxtscape_page.html, after the provider section -->
<settings-scheduled-chats-section></settings-scheduled-chats-section>
```

**Option B: Add as a separate settings page**

```typescript
// In settings router configuration:
import './nxtscape_page/scheduled_chats_section.js';

// Add route:
{
  path: '/scheduledChats',
  component: 'settings-scheduled-chats-section'
}
```

**Option C: Include in the nxtscape_page.ts imports**

```typescript
// At the top of nxtscape_page.ts:
import './scheduled_chats_section.js';
```

Then add to the template:
```html
<!-- After AI Providers section -->
<div class="settings-box">
  <settings-scheduled-chats-section></settings-scheduled-chats-section>
</div>
```

### Step 6: Update BUILD.gn for UI

Add the new UI files to the settings BUILD.gn:

```gn
# In chrome/browser/resources/settings/BUILD.gn
ts_library("nxtscape_page") {
  sources = [
    "nxtscape_page/nxtscape_page.ts",
    "nxtscape_page/models_data.ts",
    "nxtscape_page/scheduled_chats_section.ts",  # ADD THIS
  ]
}

html_to_wrapper("html_wrapper_files") {
  in_files = [
    "nxtscape_page/nxtscape_page.html",
    "nxtscape_page/models_data.html",
    "nxtscape_page/scheduled_chats_section.html",  # ADD THIS
  ]
}
```

## Testing the Feature

### 1. Create a Scheduled Chat

```javascript
// Via DevTools console or extension:
await chrome.browserOS.createScheduledChat({
  name: "Test Chat",
  prompt: "Say hello",
  providerId: "your-provider-id",
  schedule: {
    type: "cron",
    expression: "*/5 * * * *"  // Every 5 minutes
  }
});
```

### 2. List Scheduled Chats

```javascript
const chats = await chrome.browserOS.listScheduledChats();
console.log(chats);
```

### 3. Execute Immediately

```javascript
await chrome.browserOS.executeScheduledChatNow({ taskId: "task-id" });
```

### 4. Via UI

1. Open BrowserOS Settings
2. Navigate to AI Providers / Scheduled Chats section
3. Click "Schedule Chat" button
4. Fill in the form:
   - Name: "Test Daily Chat"
   - Prompt: "Generate a daily summary"
   - Provider: Select from dropdown
   - Schedule: Click "Every Day (9 AM)" preset
5. Click "Create"
6. See the new chat card appear
7. Click "▶ Run Now" to test immediately

## UI Features

### Schedule Chat Button
- Prominent button at the top of the section
- Opens a dialog for creating new scheduled chats

### Preset Schedules
Users can click preset buttons for common schedules:
- Every Hour
- Every Day (9 AM)
- Weekdays (9 AM)
- Every Monday
- Every 15 Minutes
- Every 30 Minutes

### Quick Actions
Each chat card has buttons:
- **▶ Run Now**: Execute immediately
- **⏸ Pause**: Temporarily stop (or ▶ Resume)
- **Edit**: Modify schedule or prompt
- **Delete**: Remove scheduled chat

### Status Indicators
- **Pending** (gray): Not yet executed or waiting for next run
- **Running** (blue): Currently executing
- **Success** (green): Last execution succeeded
- **Error** (red): Last execution failed

## API Reference

### Create Scheduled Chat
```javascript
chrome.browserOS.createScheduledChat({
  name: string,
  prompt: string,
  providerId: string,
  schedule: {
    type: "once" | "cron",
    expression?: string,       // For cron type
    nextRunTime?: number      // For once type (timestamp)
  },
  options?: {
    waitForCompletion?: boolean,
    timeout?: number,
    retryOnError?: boolean,
    maxRetries?: number
  }
})
```

### List Scheduled Chats
```javascript
const chats = await chrome.browserOS.listScheduledChats();
```

### Get Scheduled Chat
```javascript
const chat = await chrome.browserOS.getScheduledChat({ taskId: "..." });
```

### Update Scheduled Chat
```javascript
await chrome.browserOS.updateScheduledChat({
  taskId: "...",
  updates: { /* same structure as create */ }
});
```

### Delete Scheduled Chat
```javascript
await chrome.browserOS.deleteScheduledChat({ taskId: "..." });
```

### Pause/Resume
```javascript
await chrome.browserOS.pauseScheduledChat({ taskId: "..." });
await chrome.browserOS.resumeScheduledChat({ taskId: "..." });
```

### Execute Now
```javascript
await chrome.browserOS.executeScheduledChatNow({ taskId: "..." });
```

## Cron Expression Examples

| Expression | Description |
|------------|-------------|
| `0 9 * * *` | Every day at 9:00 AM |
| `*/15 * * * *` | Every 15 minutes |
| `0 */2 * * *` | Every 2 hours |
| `0 0 * * 0` | Every Sunday at midnight |
| `0 9 * * 1-5` | Weekdays at 9:00 AM |
| `30 8,12,17 * * *` | At 8:30 AM, 12:30 PM, 5:30 PM |

## Troubleshooting

### Scheduled chats not executing
1. Check that `ScheduledChatManager` is initialized
2. Verify task executor callback is set
3. Check browser console for errors
4. Ensure next run time is in the future

### UI not showing
1. Verify component is imported in settings page
2. Check that the element is added to HTML
3. Look for JavaScript errors in console
4. Ensure BUILD.gn includes the new files

### API calls failing
1. Check that extension has `browserOS` permission
2. Verify API implementations are compiled in
3. Check that provider IDs are valid

## Documentation

- **Backend**: `packages/browseros/chromium_patches/chrome/browser/browseros_server/SCHEDULED_CHATS_README.md`
- **UI**: `packages/browseros/chromium_patches/chrome/browser/resources/settings/nxtscape_page/SCHEDULED_CHATS_UI_README.md`
- **This Guide**: `SCHEDULED_CHATS_INTEGRATION.md`

## Next Steps

1. **Build BrowserOS** with the new components
2. **Initialize** the ScheduledChatManager during startup
3. **Implement** the task executor callback
4. **Add UI** to the settings page
5. **Test** creating and running scheduled chats
6. **Customize** presets or styling as needed

## Support

For issues or questions:
- Check the documentation files
- Review the code comments
- Test with simple schedules first (e.g., every minute)
- Use browser DevTools to debug
