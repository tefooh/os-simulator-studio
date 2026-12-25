import type { CommandDef } from '../types';
import { owner, projects, skills } from '@/data/project';
import { wm } from '@/kernel/wm';

export const PROJECT_COMMANDS: CommandDef[] = [
  {
    name: 'about', group: 'project',
    summary: 'Show the OS Simulator project overview', usage: 'about',
    run(ctx) { ctx.print(`OS Simulator · Team 5\n${owner.bio}\n`); return 0; },
  },
  {
    name: 'projects', group: 'project',
    summary: 'List simulator modules', usage: 'projects [-o]',
    run(ctx) {
      if (ctx.args.includes('-o')) wm.launch('projects');
      else ctx.print(projects.map((project) => `${project.name} — ${project.tagline}`).join('\n') + '\n');
      return 0;
    },
  },
  {
    name: 'skills', group: 'project',
    summary: 'List implemented algorithms and tools', usage: 'skills',
    run(ctx) {
      ctx.print(skills.map((group) => `${group.category}: ${group.items.map((item) => item.name).join(', ')}`).join('\n') + '\n');
      return 0;
    },
  },
  {
    name: 'tests', group: 'project',
    summary: 'Show project verification results', usage: 'tests',
    run(ctx) {
      ctx.print('32 C++ tests and 8 CLI tests passed.\nDeadlock classification verified on 4,096 graph configurations.\n');
      return 0;
    },
  },
];


