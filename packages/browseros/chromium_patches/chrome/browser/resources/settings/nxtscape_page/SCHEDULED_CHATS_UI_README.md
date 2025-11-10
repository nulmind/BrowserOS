# Scheduled Chats UI Component

## Overview

This is a user-friendly UI component for managing scheduled AI chat interactions in BrowserOS settings. It provides a convenient button-driven interface for creating, editing, and managing scheduled chats without needing to write code or understand cron syntax.

## Integration

### Adding to Settings Page

To add the Scheduled Chats section to your settings page:

1. **Import the component** in your settings page:
```typescript
import './nxtscape_page/scheduled_chats_section.js';
```

2. **Add the element** to your HTML:
```html
<settings-scheduled-chats-section></settings-scheduled-chats-section>
```

3. **Add to BUILD.gn** (if needed):
```gn
sources = [
  ...
  "nxtscape_page/scheduled_chats_section.ts",
  "nxtscape_page/scheduled_chats_section.html",
]
```

## Features

### Main Interface

- **Schedule Chat Button**: Prominent button to create new scheduled chats
- **Chat Cards**: Visual cards showing all scheduled chats with key information
- **Empty State**: Friendly message when no chats are scheduled

### Chat Cards Display

Each card shows:
- **Name**: Custom name for the scheduled chat
- **Provider**: Which AI provider will be used
- **Prompt Preview**: First two lines of the prompt
- **Schedule Description**: Human-readable schedule (e.g., "Every Day (9 AM)")
- **Next Run**: When the chat will run next
- **Last Run**: When it last executed
- **Status Badge**: Current status (pending, running, success, error)
- **Run Count**: How many times it has executed

### Quick Actions

Each card has convenient buttons:
- **▶ Run Now**: Execute the chat immediately
- **⏸ Pause**: Temporarily stop execution (or ▶ Resume)
- **Edit**: Modify the scheduled chat
- **Delete**: Remove the scheduled chat

### Create/Edit Dialog

The dialog provides an intuitive interface with:

#### Basic Information
- **Name**: Give your scheduled chat a memorable name
- **Prompt**: Enter the full prompt for the AI
- **AI Provider**: Select from configured providers

#### Schedule Options (Tabbed Interface)

**1. Quick Schedule (Preset)**
- Visual grid of common schedules:
  - Every Hour
  - Every Day (9 AM)
  - Weekdays (9 AM)
  - Every Monday
  - Every 15 Minutes
  - Every 30 Minutes
- Click any preset to select it
- Shows description for each option

**2. Custom Cron**
- Manual cron expression input
- Helpful format hint shown below input
- For advanced users who need custom schedules

**3. One-Time**
- Date and time picker
- Schedule a chat to run once at a specific time
- Uses native datetime-local input

#### Advanced Options

- **Wait for completion**: Block until response received
- **Retry on error**: Automatically retry failed executions
- **Timeout**: Maximum execution time (default 5 minutes)
- **Max Retries**: Number of retry attempts (0-10)

### Status Toast

Shows temporary success/error messages:
- "Scheduled chat created"
- "Scheduled chat updated"
- "Scheduled chat deleted"
- "Scheduled chat triggered"

## User Workflow

### Creating a Scheduled Chat

1. Click "Schedule Chat" button
2. Enter name (e.g., "Daily standup reminder")
3. Write prompt (e.g., "Generate a daily standup reminder")
4. Select AI provider from dropdown
5. Choose schedule:
   - **Quick**: Click a preset like "Every Day (9 AM)"
   - **Custom**: Enter cron expression like `0 */2 * * *`
   - **One-Time**: Pick a date and time
6. Optionally configure retry/timeout settings
7. Click "Create"

### Editing a Scheduled Chat

1. Click "Edit" on any chat card
2. Modify any fields
3. Click "Save"

### Managing Execution

- **Run Now**: Click ▶ to test or manually trigger
- **Pause**: Click ⏸ to temporarily stop (schedule remains intact)
- **Resume**: Click ▶ to restart paused chat
- **Delete**: Click "Delete" and confirm

## Example Schedules

The preset buttons make it easy to create common schedules:

| Preset | Cron Expression | Description |
|--------|-----------------|-------------|
| Every Hour | `0 * * * *` | At the start of every hour |
| Every Day (9 AM) | `0 9 * * *` | Daily at 9:00 AM |
| Weekdays (9 AM) | `0 9 * * 1-5` | Monday-Friday at 9:00 AM |
| Every Monday | `0 9 * * 1` | Weekly on Monday at 9:00 AM |
| Every 15 Minutes | `*/15 * * * *` | Four times per hour |
| Every 30 Minutes | `*/30 * * * *` | Twice per hour |

## Visual Design

The UI follows BrowserOS design patterns:

- **Cards**: Clean cards with hover effects for each scheduled chat
- **Color-coded Status**:
  - Gray: Pending
  - Blue: Running
  - Green: Success
  - Red: Error
- **Action Buttons**: Clear, consistent button styling
- **Dialogs**: Modal dialogs for create/edit operations
- **Responsive Layout**: Works on various screen sizes

## API Integration

The component automatically:
- Loads scheduled chats on mount using `chrome.browserOS.listScheduledChats()`
- Loads AI providers from preferences
- Creates chats via `chrome.browserOS.createScheduledChat()`
- Updates via `chrome.browserOS.updateScheduledChat()`
- Deletes via `chrome.browserOS.deleteScheduledChat()`
- Pauses via `chrome.browserOS.pauseScheduledChat()`
- Resumes via `chrome.browserOS.resumeScheduledChat()`
- Executes via `chrome.browserOS.executeScheduledChatNow()`

## Error Handling

- **Validation**: Checks required fields before saving
- **Confirmation**: Asks for confirmation before deleting
- **Error Messages**: Shows clear error messages via toast
- **Console Logging**: Logs errors for debugging

## Accessibility

- Semantic HTML structure
- Proper labels for form inputs
- Keyboard navigation support
- Clear button text and titles

## Browser Compatibility

- Built with Polymer 3
- Uses Chromium Resources (cr-elements)
- Compatible with BrowserOS (Chromium fork)

## Customization

To customize the presets, modify the `SCHEDULE_PRESETS` array in `scheduled_chats_section.ts`:

```typescript
const SCHEDULE_PRESETS: SchedulePreset[] = [
  {
    name: 'Every 2 Hours',
    description: 'Twelve times per day',
    type: 'cron',
    expression: '0 */2 * * *'
  },
  // Add more presets...
];
```

## Future Enhancements

Potential improvements:
- Visual cron builder (drag-and-drop)
- Execution history viewer
- Bulk operations (pause all, delete all)
- Duplicate scheduled chat
- Template library
- Execution analytics
- Notification preferences
- Export/import scheduled chats
