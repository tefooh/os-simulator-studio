import { osInfo, projects } from '@/data/project';
import type { Locale } from '@/kernel/types';
import type { MailMessage } from './types';

export const SEED_IDS = ['welcome', 'projects', 'contact', 'system'] as const;
export type SeedId = (typeof SEED_IDS)[number];
export const SEED_DEFAULTS: Record<SeedId, { read: boolean; flagged: boolean }> = {
  welcome: { read: false, flagged: false },
  projects: { read: false, flagged: false },
  contact: { read: false, flagged: true },
  system: { read: false, flagged: false },
};
export const SYSTEM_ADDRESS = 'no-reply@ossimulator.local';

export function buildSeedMessages(_locale: Locale, seededAt: number, me: { name: string }): MailMessage[] {
  const messages: { id: SeedId; subject: string; body: string }[] = [
    { id: 'welcome', subject: 'Welcome to OS Simulator', body: 'Team 5 welcomes you to the Operating Systems Simulator. Open OS Simulator from the Dock to run the C++ experiments.' },
    { id: 'projects', subject: 'Simulator modules', body: projects.map((p) => `- **${p.name}** — ${p.tagline}`).join('\n') },
    { id: 'contact', subject: 'Project Team', body: 'The Operating Systems project was developed by Team 5. Open Project Team for the module overview.' },
    { id: 'system', subject: 'System information', body: `**${osInfo.name}** · Team 5\n\nVersion ${osInfo.version}\n\nThe desktop provides access to the simulator, Terminal and system settings.` },
  ];
  return messages.map((message, index) => ({
    ...message,
    seed: true,
    mailbox: 'inbox',
    from: { name: 'OS Simulator · Team 5', email: SYSTEM_ADDRESS },
    to: [{ name: me.name, email: '' }],
    date: seededAt - (index + 1) * 60_000,
    ...SEED_DEFAULTS[message.id],
    extra: message.id,
  }));
}


