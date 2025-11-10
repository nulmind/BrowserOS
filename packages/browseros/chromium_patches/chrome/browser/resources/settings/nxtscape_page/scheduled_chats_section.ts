// Copyright 2024 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview 'settings-scheduled-chats-section' for managing scheduled AI chats.
 */

import '../settings_page/settings_section.js';
import '../settings_page_styles.css.js';
import '../settings_shared.css.js';
import 'chrome://resources/cr_elements/cr_button/cr_button.js';
import 'chrome://resources/cr_elements/cr_icon/cr_icon.js';
import 'chrome://resources/cr_elements/icons.html.js';
import 'chrome://resources/cr_elements/cr_input/cr_input.js';
import 'chrome://resources/cr_elements/cr_dialog/cr_dialog.js';

import {PrefsMixin} from '/shared/settings/prefs/prefs_mixin.js';
import {PolymerElement} from 'chrome://resources/polymer/v3_0/polymer/polymer_bundled.min.js';

import {getTemplate} from './scheduled_chats_section.html.js';

const SettingsScheduledChatsSectionElementBase = PrefsMixin(PolymerElement);

export interface ScheduledChat {
  id: string;
  name: string;
  prompt: string;
  providerId: string;
  schedule: {
    type: 'once' | 'cron';
    expression: string;
    nextRun: number;
  };
  status: {
    status: 'pending' | 'running' | 'success' | 'error';
    lastRun: number;
    lastResult: string;
    runCount: number;
  };
  options: {
    waitForCompletion: boolean;
    timeout: number;
    retryOnError: boolean;
    maxRetries: number;
  };
  createdAt: number;
  updatedAt: number;
}

interface SchedulePreset {
  name: string;
  description: string;
  type: 'cron';
  expression: string;
}

const SCHEDULE_PRESETS: SchedulePreset[] = [
  { name: 'Every Hour', description: 'Run every hour', type: 'cron', expression: '0 * * * *' },
  { name: 'Every Day (9 AM)', description: 'Daily at 9:00 AM', type: 'cron', expression: '0 9 * * *' },
  { name: 'Weekdays (9 AM)', description: 'Mon-Fri at 9:00 AM', type: 'cron', expression: '0 9 * * 1-5' },
  { name: 'Every Monday', description: 'Weekly on Monday at 9:00 AM', type: 'cron', expression: '0 9 * * 1' },
  { name: 'Every 15 Minutes', description: 'Four times per hour', type: 'cron', expression: '*/15 * * * *' },
  { name: 'Every 30 Minutes', description: 'Twice per hour', type: 'cron', expression: '*/30 * * * *' },
];

export class SettingsScheduledChatsSectionElement extends SettingsScheduledChatsSectionElementBase {
  static get is() {
    return 'settings-scheduled-chats-section';
  }

  static get template() {
    return getTemplate();
  }

  static get properties() {
    return {
      scheduledChats_: {
        type: Array,
        value: () => [],
      },
      providers_: {
        type: Array,
        value: () => [],
      },
      showDialog_: {
        type: Boolean,
        value: false,
      },
      dialogMode_: {
        type: String,
        value: 'create', // 'create' or 'edit'
      },
      dialogTaskId_: String,
      dialogName_: String,
      dialogPrompt_: String,
      dialogProviderId_: String,
      dialogScheduleType_: {
        type: String,
        value: 'preset',
      },
      dialogPreset_: {
        type: String,
        value: '0 9 * * *',
      },
      dialogCronExpression_: String,
      dialogOnceDateTime_: String,
      dialogWaitForCompletion_: {
        type: Boolean,
        value: true,
      },
      dialogTimeout_: {
        type: Number,
        value: 300000,
      },
      dialogRetryOnError_: {
        type: Boolean,
        value: false,
      },
      dialogMaxRetries_: {
        type: Number,
        value: 3,
      },
      schedulePresets_: {
        type: Array,
        value: () => SCHEDULE_PRESETS,
      },
    };
  }

  private scheduledChats_: ScheduledChat[];
  private providers_: any[];
  private showDialog_: boolean;
  private dialogMode_: 'create' | 'edit';
  private dialogTaskId_: string;
  private dialogName_: string;
  private dialogPrompt_: string;
  private dialogProviderId_: string;
  private dialogScheduleType_: 'preset' | 'cron' | 'once';
  private dialogPreset_: string;
  private dialogCronExpression_: string;
  private dialogOnceDateTime_: string;
  private dialogWaitForCompletion_: boolean;
  private dialogTimeout_: number;
  private dialogRetryOnError_: boolean;
  private dialogMaxRetries_: number;
  private schedulePresets_: SchedulePreset[];

  override connectedCallback() {
    super.connectedCallback();
    this.loadScheduledChats_();
    this.loadProviders_();
  }

  private async loadScheduledChats_() {
    try {
      // @ts-ignore - browserOS API
      const chats = await chrome.browserOS.listScheduledChats();
      this.scheduledChats_ = chats || [];
    } catch (error) {
      console.error('Failed to load scheduled chats:', error);
      this.scheduledChats_ = [];
    }
  }

  private loadProviders_() {
    try {
      const prefs = this.getPref('browseros.providers');
      if (prefs && prefs.value) {
        const providersData = JSON.parse(prefs.value);
        this.providers_ = providersData.providers || [];
      }
    } catch (error) {
      console.error('Failed to load providers:', error);
      this.providers_ = [];
    }
  }

  private onAddScheduledChat_() {
    this.dialogMode_ = 'create';
    this.dialogTaskId_ = '';
    this.dialogName_ = '';
    this.dialogPrompt_ = '';
    this.dialogProviderId_ = this.providers_.length > 0 ? this.providers_[0].id : '';
    this.dialogScheduleType_ = 'preset';
    this.dialogPreset_ = '0 9 * * *';
    this.dialogCronExpression_ = '';
    this.dialogOnceDateTime_ = this.getDefaultDateTime_();
    this.dialogWaitForCompletion_ = true;
    this.dialogTimeout_ = 300000;
    this.dialogRetryOnError_ = false;
    this.dialogMaxRetries_ = 3;
    this.showDialog_ = true;
  }

  private onEditScheduledChat_(e: Event) {
    const target = e.currentTarget as HTMLElement;
    const taskId = target.dataset['taskId'];
    if (!taskId) return;

    const chat = this.scheduledChats_.find(c => c.id === taskId);
    if (!chat) return;

    this.dialogMode_ = 'edit';
    this.dialogTaskId_ = chat.id;
    this.dialogName_ = chat.name;
    this.dialogPrompt_ = chat.prompt;
    this.dialogProviderId_ = chat.providerId;

    if (chat.schedule.type === 'once') {
      this.dialogScheduleType_ = 'once';
      this.dialogOnceDateTime_ = this.timestampToDateTime_(chat.schedule.nextRun);
    } else {
      // Check if it matches a preset
      const preset = SCHEDULE_PRESETS.find(p => p.expression === chat.schedule.expression);
      if (preset) {
        this.dialogScheduleType_ = 'preset';
        this.dialogPreset_ = preset.expression;
      } else {
        this.dialogScheduleType_ = 'cron';
        this.dialogCronExpression_ = chat.schedule.expression;
      }
    }

    this.dialogWaitForCompletion_ = chat.options.waitForCompletion;
    this.dialogTimeout_ = chat.options.timeout;
    this.dialogRetryOnError_ = chat.options.retryOnError;
    this.dialogMaxRetries_ = chat.options.maxRetries;

    this.showDialog_ = true;
  }

  private async onDeleteScheduledChat_(e: Event) {
    const target = e.currentTarget as HTMLElement;
    const taskId = target.dataset['taskId'];
    if (!taskId) return;

    if (!confirm('Are you sure you want to delete this scheduled chat?')) {
      return;
    }

    try {
      // @ts-ignore - browserOS API
      await chrome.browserOS.deleteScheduledChat({ taskId });
      await this.loadScheduledChats_();
      this.showStatusMessage_('Scheduled chat deleted');
    } catch (error) {
      console.error('Failed to delete scheduled chat:', error);
      this.showStatusMessage_('Failed to delete scheduled chat', true);
    }
  }

  private async onTogglePause_(e: Event) {
    const target = e.currentTarget as HTMLElement;
    const taskId = target.dataset['taskId'];
    const isPaused = target.dataset['isPaused'] === 'true';

    if (!taskId) return;

    try {
      if (isPaused) {
        // @ts-ignore - browserOS API
        await chrome.browserOS.resumeScheduledChat({ taskId });
        this.showStatusMessage_('Scheduled chat resumed');
      } else {
        // @ts-ignore - browserOS API
        await chrome.browserOS.pauseScheduledChat({ taskId });
        this.showStatusMessage_('Scheduled chat paused');
      }
      await this.loadScheduledChats_();
    } catch (error) {
      console.error('Failed to toggle pause:', error);
      this.showStatusMessage_('Failed to update scheduled chat', true);
    }
  }

  private async onExecuteNow_(e: Event) {
    const target = e.currentTarget as HTMLElement;
    const taskId = target.dataset['taskId'];
    if (!taskId) return;

    try {
      // @ts-ignore - browserOS API
      await chrome.browserOS.executeScheduledChatNow({ taskId });
      this.showStatusMessage_('Scheduled chat triggered');
      // Reload after a short delay to see updated status
      setTimeout(() => this.loadScheduledChats_(), 1000);
    } catch (error) {
      console.error('Failed to execute scheduled chat:', error);
      this.showStatusMessage_('Failed to execute scheduled chat', true);
    }
  }

  private async onSaveScheduledChat_() {
    // Validate inputs
    if (!this.dialogName_ || !this.dialogPrompt_ || !this.dialogProviderId_) {
      this.showStatusMessage_('Please fill in all required fields', true);
      return;
    }

    let scheduleData: any;

    if (this.dialogScheduleType_ === 'once') {
      if (!this.dialogOnceDateTime_) {
        this.showStatusMessage_('Please select a date and time', true);
        return;
      }
      scheduleData = {
        type: 'once',
        nextRunTime: new Date(this.dialogOnceDateTime_).getTime(),
      };
    } else {
      const expression = this.dialogScheduleType_ === 'preset'
        ? this.dialogPreset_
        : this.dialogCronExpression_;

      if (!expression) {
        this.showStatusMessage_('Please enter a cron expression', true);
        return;
      }

      scheduleData = {
        type: 'cron',
        expression: expression,
      };
    }

    const chatData = {
      name: this.dialogName_,
      prompt: this.dialogPrompt_,
      providerId: this.dialogProviderId_,
      schedule: scheduleData,
      options: {
        waitForCompletion: this.dialogWaitForCompletion_,
        timeout: this.dialogTimeout_,
        retryOnError: this.dialogRetryOnError_,
        maxRetries: this.dialogMaxRetries_,
      },
    };

    try {
      if (this.dialogMode_ === 'create') {
        // @ts-ignore - browserOS API
        await chrome.browserOS.createScheduledChat(chatData);
        this.showStatusMessage_('Scheduled chat created');
      } else {
        // @ts-ignore - browserOS API
        await chrome.browserOS.updateScheduledChat({
          taskId: this.dialogTaskId_,
          updates: chatData,
        });
        this.showStatusMessage_('Scheduled chat updated');
      }

      this.showDialog_ = false;
      await this.loadScheduledChats_();
    } catch (error) {
      console.error('Failed to save scheduled chat:', error);
      this.showStatusMessage_('Failed to save scheduled chat', true);
    }
  }

  private onCancelDialog_() {
    this.showDialog_ = false;
  }

  private getDefaultDateTime_(): string {
    const now = new Date();
    now.setHours(now.getHours() + 1);
    now.setMinutes(0);
    now.setSeconds(0);
    now.setMilliseconds(0);
    return now.toISOString().slice(0, 16);
  }

  private timestampToDateTime_(timestamp: number): string {
    return new Date(timestamp).toISOString().slice(0, 16);
  }

  private formatNextRun_(chat: ScheduledChat): string {
    if (!chat.schedule.nextRun) return 'Not scheduled';
    const date = new Date(chat.schedule.nextRun);
    return date.toLocaleString();
  }

  private formatLastRun_(chat: ScheduledChat): string {
    if (!chat.status.lastRun) return 'Never';
    const date = new Date(chat.status.lastRun);
    return date.toLocaleString();
  }

  private getScheduleDescription_(chat: ScheduledChat): string {
    if (chat.schedule.type === 'once') {
      return 'One-time';
    }

    const preset = SCHEDULE_PRESETS.find(p => p.expression === chat.schedule.expression);
    if (preset) {
      return preset.name;
    }

    return `Cron: ${chat.schedule.expression}`;
  }

  private getProviderName_(providerId: string): string {
    const provider = this.providers_.find(p => p.id === providerId);
    return provider ? provider.name : providerId;
  }

  private getStatusClass_(status: string): string {
    return `status-badge status-${status}`;
  }

  private isPaused_(chat: ScheduledChat): boolean {
    // This would need to be tracked in the backend
    return false; // Placeholder
  }

  private getPresetDescription_(expression: string): string {
    const preset = this.schedulePresets_.find(p => p.expression === expression);
    return preset ? preset.description : '';
  }

  private showStatusMessage_(message: string, isError = false) {
    const statusDiv = this.shadowRoot?.getElementById('statusMessage');
    if (statusDiv) {
      statusDiv.textContent = message;
      statusDiv.className = isError ? 'status-toast error' : 'status-toast';
      statusDiv.classList.add('show');
      setTimeout(() => statusDiv.classList.remove('show'), 3000);
    }
  }
}

customElements.define(
  SettingsScheduledChatsSectionElement.is,
  SettingsScheduledChatsSectionElement
);
