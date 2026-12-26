// WebView2 host adapter. The renderer and its tests share the same message API.
import { parseDocument, type Block } from './document';
type Channel = {
  postMessage(value: string): void;
  addEventListener(name: 'message', callback: (event: MessageEvent<string>) => void): void;
};
const channel = (window as any).chrome.webview as Channel;
let blocks: Block[] = [];
const send = (message: unknown) => window.dispatchEvent(new MessageEvent('message', { data: message }));
channel.addEventListener('message', ({ data }) => {
  const [kind, value, extra] = data.split('\n', 3);
  if (kind === 'source') {
    const text = data.slice(data.indexOf('\n', 7) + 1);
    document.body.className = value.startsWith('dark') ? 'vscode-dark' : 'vscode-light';
    const root = value.split(':')[2];
    blocks = parseDocument(text, path => {
      if (!root) return;
      try {
        const parts = decodeURIComponent(path.split(/[?#]/)[0]).split('/');
        if (parts.some(p => !p || p === '..' || /[:\\\0]/.test(p))) return;
        return 'https://images.invalid/' + parts.map(encodeURIComponent).join('/') + '?doc=' + root;
      } catch { return; }
    }, value.split(':')[1] === 'mermaid');
    send({ type: 'document', blocks });
  } else if (kind === 'dock') {
    send({ type: 'dock', detached: value === 'floating' });
  } else if (kind === 'pdf') {
    send({ type: 'pdf', result: value });
  } else if (kind === 'downloaded' || kind === 'copied') {
    send({ type: kind, id: value, ok: extra === 'ok', cancelled: extra === 'cancel' });
  }
});
(window as any).acquireVsCodeApi = () => ({
  getState() { return JSON.parse(localStorage.getItem('appearance') || 'null'); },
  setState(value: unknown) { localStorage.setItem('appearance', JSON.stringify(value)); },
  postMessage(m: { type: string; id: string; data: string; url: string; path: string }) {
    const diagram = blocks.flatMap(b => b.kind === 'diagram' ? [b] : b.diagrams ?? []).find(d => d.id === m.id);
    switch (m.type) {
      case 'ready': case 'toggleDocking': case 'exportPdf': case 'reload': channel.postMessage(m.type); break;
      case 'copy': if (diagram) channel.postMessage('copy\n' + diagram.id + '\n' + diagram.source); break;
      case 'download': if (diagram) channel.postMessage('download\n' + diagram.id + '\n' + m.data); break;
      case 'openExternal':
        if (blocks.some(b => b.kind === 'prose' && b.externalLinks?.includes(m.url)) && /^https?:\/\//i.test(m.url))
          channel.postMessage('url\n' + new URL(m.url).href);
        break;
      case 'openFile':
        if (blocks.some(b => b.kind === 'prose' && b.links?.includes(m.path))) {
          try { channel.postMessage('file\n' + decodeURIComponent(m.path.split(/[?#]/)[0])); } catch { return; }
        }
    }
  }
});
