-- ============================================================
--  Esquema de la base de datos (Supabase / Postgres)
--  Ejecutar UNA SOLA VEZ en el proyecto Supabase: SQL Editor -> Run
--  Sin esto, main.py falla: la tabla 'morse_messages' no existe.
-- ============================================================

-- 1. Tabla de mensajes -------------------------------------------------
create table if not exists public.morse_messages (
    id          bigint generated always as identity primary key,
    message     text        not null check (char_length(message) between 1 and 500),
    source      text        not null default 'arduino',
    created_at  timestamptz not null default now()
);

-- Índice para consultar "los ultimos N mensajes" por fecha.
create index if not exists morse_messages_created_at_idx
    on public.morse_messages (created_at desc);

-- 2. Row Level Security ------------------------------------------------
-- Sin autenticacion: el rol anonimo puede insertar (Arduino) y leer (Android).
-- Sin estas politicas, Supabase RECHAZA los INSERT de main.py.
alter table public.morse_messages enable row level security;

drop policy if exists "anon puede insertar mensajes" on public.morse_messages;
create policy "anon puede insertar mensajes"
    on public.morse_messages
    for insert
    to anon
    with check (true);

drop policy if exists "anon puede leer mensajes" on public.morse_messages;
create policy "anon puede leer mensajes"
    on public.morse_messages
    for select
    to anon
    using (true);

-- Deliberadamente NO se concede UPDATE ni DELETE al rol anonimo: el cliente movil
-- es de solo lectura y el Arduino solo anade. Asi, la clave publica que viaja en la
-- app no permite borrar el historial.

-- 3. Realtime ----------------------------------------------------------
do $$
begin
    if not exists (
        select 1 from pg_publication_tables
        where pubname = 'supabase_realtime'
          and schemaname = 'public'
          and tablename  = 'morse_messages'
    ) then
        alter publication supabase_realtime add table public.morse_messages;
    end if;
end $$;

-- 4. Comprobacion ------------------------------------------------------
select 'OK: tabla morse_messages creada' as resultado;
