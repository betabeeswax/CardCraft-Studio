// CardCraft Studio: serves the app, and keeps accounts and projects in D1
const json = (body, status = 200) => new Response(JSON.stringify(body), { status, headers: { 'Content-Type': 'application/json', 'Cache-Control': 'no-store' } });
const fail = (error, status = 400) => json({ error }, status);
const enc = new TextEncoder();
const hex = b => [...new Uint8Array(b)].map(x => x.toString(16).padStart(2, '0')).join('');
const rand = n => hex(crypto.getRandomValues(new Uint8Array(n)));
const sha = async t => hex(await crypto.subtle.digest('SHA-256', enc.encode(t)));
async function passwordHash(password, salt) {
  const key = await crypto.subtle.importKey('raw', enc.encode(password), 'PBKDF2', false, ['deriveBits']);
  return hex(await crypto.subtle.deriveBits({ name: 'PBKDF2', hash: 'SHA-256', salt: enc.encode(salt), iterations: 100000 }, key, 256));
}
async function newSession(db, userId, email) {
  const token = rand(32);
  await db.prepare('INSERT INTO sessions VALUES (?,?,?)').bind(await sha(token), userId, Date.now() + 30 * 864e5).run();
  return json({ token, email });
}

async function api(req, env, path) {
  const db = env.DB, method = req.method;
  if (method === 'POST' && (path === '/api/signup' || path === '/api/login')) {
    if (env.LIMIT && !(await env.LIMIT.limit({ key: req.headers.get('CF-Connecting-IP') || 'local' })).success) return fail('Too many tries. Wait a minute.', 429);
    const body = await req.json().catch(() => ({}));
    const email = String(body.email || '').trim().toLowerCase(), password = String(body.password || '');
    if (!/^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(email) || email.length > 200) return fail('Enter a real email address.');
    if (password.length < 8 || password.length > 200) return fail('Use a password of at least 8 characters.');
    const user = await db.prepare('SELECT * FROM users WHERE email = ?').bind(email).first();
    if (path === '/api/signup') {
      if (user) return fail('That email already has an account.', 409);
      const id = crypto.randomUUID(), salt = rand(16);
      await db.prepare('INSERT INTO users VALUES (?,?,?,?,?)').bind(id, email, salt, await passwordHash(password, salt), Date.now()).run();
      return newSession(db, id, email);
    }
    const hash = await passwordHash(password, user ? user.salt : 'none');
    if (!user || hash !== user.hash) return fail('Wrong email or password.', 401);
    return newSession(db, user.id, email);
  }

  const tokenHash = await sha((req.headers.get('Authorization') || '').replace('Bearer ', ''));
  const session = await db.prepare('SELECT user_id FROM sessions WHERE token_hash = ? AND expires > ?').bind(tokenHash, Date.now()).first();
  if (!session) return fail('Please sign in again.', 401);
  const uid = session.user_id;

  if (method === 'POST' && path === '/api/logout') {
    await db.prepare('DELETE FROM sessions WHERE token_hash = ?').bind(tokenHash).run();
    return json({});
  }
  if (method === 'GET' && path === '/api/projects') {
    const { results } = await db.prepare('SELECT id, name, data, updated FROM projects WHERE user_id = ?').bind(uid).all();
    return json(results);
  }
  if (method === 'POST' && path === '/api/projects') {
    const p = await req.json().catch(() => null);
    if (!p || typeof p.id !== 'string' || p.id.length > 60 || typeof p.data !== 'string' || !Number.isFinite(p.updated)) return fail('Bad project.');
    if (enc.encode(p.data).length > 1800000) return fail('This project is too big to save online.', 413);
    const { n } = await db.prepare('SELECT COUNT(*) AS n FROM projects WHERE user_id = ? AND id != ?').bind(uid, p.id).first();
    if (n >= 100) return fail('You can keep 100 projects online.', 403);
    await db.prepare('INSERT INTO projects VALUES (?,?,?,?,?) ON CONFLICT(user_id, id) DO UPDATE SET name = excluded.name, data = excluded.data, updated = excluded.updated WHERE excluded.updated >= projects.updated')
      .bind(uid, p.id, String(p.name || 'Project').slice(0, 100), p.data, p.updated).run();
    return json({});
  }
  if (method === 'DELETE' && path.startsWith('/api/projects/')) {
    await db.prepare('DELETE FROM projects WHERE user_id = ? AND id = ?').bind(uid, path.slice('/api/projects/'.length)).run();
    return json({});
  }
  return fail('Not found.', 404);
}

export default {
  async fetch(req, env) {
    const { pathname } = new URL(req.url);
    if (!pathname.startsWith('/api/')) return env.ASSETS.fetch(req);
    try { return await api(req, env, pathname); }
    catch (e) { console.error(e); return fail('Something went wrong on the server.', 500); }
  }
};
