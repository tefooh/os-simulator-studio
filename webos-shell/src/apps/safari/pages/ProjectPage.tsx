import { osInfo, projects } from '@/data/project';
import { wm } from '@/kernel/wm';
import type { PageAPI } from './api';

export function ProjectPage({ api: _api }: { api: PageAPI }) {
  return (
    <main style={{ maxWidth: 800, margin: '0 auto', padding: '36px 24px', fontFamily: 'system-ui, sans-serif' }}>
      <p style={{ opacity: .65 }}>Team 5</p>
      <h1 style={{ fontSize: 38 }}>{osInfo.name}</h1>
      <p>A modular C++ simulator for operating systems experiments.</p>
      {projects.map((project) => (
        <section key={project.id} style={{ margin: '24px 0', borderTop: '1px solid #8885' }}>
          <h2>{project.name}</h2>
          <p>{typeof project.description === 'string' ? project.description : project.description.en}</p>
          <button onClick={() => wm.launch('projects', { project: project.id })}>View module</button>
        </section>
      ))}
      <button onClick={() => wm.launch('os-simulator')}>Open OS Simulator</button>
    </main>
  );
}


