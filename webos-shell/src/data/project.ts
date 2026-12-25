import type { LString } from '@/kernel/types';

export const osInfo = {
  name: 'OS Simulator',
  version: '1.0',
  codename: 'Team 5',
  build: 'OS5001',
  machine: 'OS Simulator',
  machineShort: 'OSSimulator',
  chip: 'C++ simulation engine',
  memory: '16 GB',
  year: 2026,
};

export const owner = {
  handle: 'team5',
  name: 'Team 5' as LString,
  role: 'Operating Systems Project Team',
  location: 'Operating Systems Lab',
  tagline: 'OS Simulator',
  bio: 'Team 5 developed a modular C++ simulator for CPU scheduling, virtual memory management and deadlock detection.',
  email: '',
  links: { github: '', linkedin: '', blog: '', website: '' },
  avatar: '/team5.svg',
  bootGreeting: 'OS Simulator · Team 5',
};

export interface Skill { name: string }
export const skills: { category: LString; items: Skill[] }[] = [
  { category: 'Implementation', items: [{ name: 'C++20' }, { name: 'Command-line interface' }] },
  { category: 'Algorithms', items: [{ name: 'Round Robin' }, { name: 'SJF' }, { name: 'Priority' }, { name: 'MLFQ' }, { name: 'FIFO' }, { name: 'LRU' }, { name: 'Strongly connected components' }] },
];

export interface Experience {
  company: LString;
  role: LString;
  period: string;
  description: LString;
  highlights: LString[];
}
export const experience: Experience[] = [];
export interface Award { date: string; title: LString; detail?: LString; result?: LString; href?: string }
export const awards: Award[] = [];
export const education: { school: LString; degree: LString; period: string }[] = [];

export interface Project {
  id: string;
  name: string;
  year: number;
  tagline: LString;
  description: LString;
  role: LString;
  tags: string[];
  cover: string;
  color: string;
  links: { demo?: string; github?: string; instagram?: string };
  highlights: LString[];
  featured?: boolean;
}

export const projects: Project[] = [
  {
    id: 'scheduling',
    name: 'CPU Scheduling',
    year: 2026,
    tagline: 'Compare four scheduling algorithms using the same workload.',
    description: 'The simulator executes Round Robin, Shortest Job First, Priority Scheduling and a three-level Multi-Level Feedback Queue. It reports timelines and process performance metrics.',
    role: 'Scheduling module',
    tags: ['C++', 'CPU', 'Scheduling'],
    cover: '/team5-scheduling.svg',
    color: '#58687e',
    links: {},
    highlights: ['Configurable Round Robin quantum', 'Waiting, turnaround and response times', 'CPU utilization and throughput'],
    featured: true,
  },
  {
    id: 'paging',
    name: 'Virtual Memory',
    year: 2026,
    tagline: 'Explore hierarchical paging and page replacement.',
    description: 'The simulator decomposes virtual addresses into page-table indices and offsets, then compares FIFO and LRU across memory references.',
    role: 'Memory management module',
    tags: ['C++', 'Paging', 'Memory'],
    cover: '/team5-paging.svg',
    color: '#58687e',
    links: {},
    highlights: ['Hierarchical page-table walks', 'FIFO and LRU replacement', 'Page hits, faults and frame contents'],
    featured: true,
  },
  {
    id: 'deadlock',
    name: 'Deadlock Detection',
    year: 2026,
    tagline: 'Identify cycles in wait-for graphs.',
    description: 'The simulator uses strongly connected components to identify deadlocked processes and distinguish them from blocked waiters.',
    role: 'Deadlock detection module',
    tags: ['C++', 'Graphs', 'Deadlock'],
    cover: '/team5-deadlock.svg',
    color: '#58687e',
    links: {},
    highlights: ['Wait-for graph construction', 'Cycle membership classification', 'Independent verification across 4,096 graphs'],
    featured: true,
  },
];

