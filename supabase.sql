create table if not exists projects (
  user_id uuid not null default auth.uid() references auth.users on delete cascade,
  id text not null,
  name text not null,
  data text not null check (octet_length(data) <= 1800000),
  updated bigint not null,
  primary key (user_id, id)
);
alter table projects enable row level security;
create policy "own projects" on projects for all to authenticated
  using ((select auth.uid()) = user_id) with check ((select auth.uid()) = user_id);
grant select, insert, update, delete on projects to authenticated;

-- sharing (already applied to the "cardcraft" project)
create table public.shared (
  id uuid primary key default gen_random_uuid(),
  user_id uuid not null default auth.uid() references auth.users on delete cascade,
  project_id text not null,
  author text not null check (char_length(author) between 1 and 30),
  title text not null check (char_length(title) <= 100),
  thumb text check (octet_length(thumb) <= 100000),
  data text not null check (octet_length(data) <= 1800000),
  updated bigint not null,
  unique (user_id, project_id)
);
create table public.reports (
  id bigint generated always as identity primary key,
  shared_id uuid not null references public.shared on delete cascade,
  user_id uuid not null default auth.uid() references auth.users on delete cascade,
  created timestamptz not null default now(),
  unique (shared_id, user_id)
);
alter table public.shared enable row level security;
alter table public.reports enable row level security;
revoke all on public.shared, public.reports from anon, authenticated;
grant select, insert, update, delete on public.shared to authenticated;
grant select (id, author, title, thumb, data, updated) on public.shared to anon;
grant insert on public.reports to authenticated;
create policy "anyone can view shared" on public.shared for select to anon, authenticated using (true);
create policy "share own" on public.shared for insert to authenticated with check ((select auth.uid()) = user_id);
create policy "update own share" on public.shared for update to authenticated using ((select auth.uid()) = user_id) with check ((select auth.uid()) = user_id);
create policy "unshare own" on public.shared for delete to authenticated using ((select auth.uid()) = user_id);
create policy "report" on public.reports for insert to authenticated with check ((select auth.uid()) = user_id);
