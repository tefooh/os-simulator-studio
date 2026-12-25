import type { AppProps } from '@/kernel/types';
import { owner, projects } from '@/data/project';
import { wm } from '@/kernel/wm';

export default function ProjectTeam(_props: AppProps) {
  return (
    <main style={{ height: '100%', overflow: 'auto', padding: '32px 28px', color: 'inherit' }}>
      <img src={owner.avatar} alt="" width={80} height={80} />
      <p style={{ opacity: .7, marginBottom: 4 }}>Operating Systems Project</p>
      <h1 style={{ fontSize: 34, margin: '0 0 12px' }}>Team 5</h1>
      <p style={{ maxWidth: 540, lineHeight: 1.6 }}>{owner.bio}</p>
      <h2>Simulator modules</h2>
      {projects.map((project) => (
        <button key={project.id} onClick={() => wm.launch('projects', { project: project.id })}
          style={{ display: 'block', width: '100%', textAlign: 'left', padding: 14, margin: '8px 0', borderRadius: 10, border: '1px solid #8885', background: '#8881', color: 'inherit', cursor: 'pointer' }}>
          <strong>{project.name}</strong>
          <div style={{ marginTop: 4, opacity: .75 }}>{typeof project.tagline === 'string' ? project.tagline : project.tagline.en}</div>
        </button>
      ))}
      <button onClick={() => wm.launch('os-simulator')} style={{ marginTop: 14, padding: '8px 14px', cursor: 'pointer' }}>Open OS Simulator</button>
    </main>
  );
}


