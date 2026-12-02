#!/usr/bin/env python3
# builds the port server's event files: the real event json found in the server packs (game/packs), converted to
# event_version 5, plus the hand-written ones in tools/port_events. every name is checked against game/assets.
# usage: tools/port_events.py [repo]   output: game/packs/events/<event_id>.json
import glob, json, os, re, struct, sys, zlib

REPO = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..'))
PACKS = os.path.join(REPO, 'game', 'packs')
DATA = os.path.join(REPO, 'game', 'assets', 'data.blpk')
DRAFTS = os.path.join(REPO, 'tools', 'port_events')
OUT = os.path.join(PACKS, 'events')

# rewards that 2.0 does not have under the server's name: 2.0 keeps the same weapons with the "1" suffix.
SWAPS = {
    'infestation_firesword_event': 'infestation_firesword1',
    'infestation_doublesaw_event': 'infestation_doublesaw1',
    'infestation_gauntlet_event': 'infestation_gauntlet1',
}

# texts the server left as "REPLACE ME".
TEXTS = {
    'night_event_sept2013': {
        'top_reward_text': 'Top ranking players will receive the Bear Gun!',
        'bounty_reward_text': 'Collect pink gems to earn new weapons and supplies!',
        'team_reward_text': 'Join or Create a team! Top ranking teams receive crowns to show your superiority!',
        'hint_text': 'You can return to your episode any time without losing progress!',
    },
}


def djb2(text):
    h = 5381
    for c in text.encode('latin1'):
        h = (h * 33 + c) & 0xffffffff
    return h


def read_pack(path):
    d = open(path, 'rb').read()
    if d[:8] != b'BLFFBLPK':
        raise SystemExit('not a blpk: ' + path)
    n, = struct.unpack_from('<I', d, 0x2c)
    return d, [struct.unpack_from('<3I', d, 0x30 + i * 12) for i in range(n)]


def body(d, off, size):
    # BLFF header is 0x2c bytes; a compressed body is a u32 size then a zlib stream.
    blob = d[off:off + size]
    dsize, flags = struct.unpack_from('<2I', blob, 0x10)
    data = blob[0x2c:0x2c + dsize]
    return zlib.decompress(data[4:]) if flags & 1 else data


def entry(pack, name):
    d, ents = pack
    for nh, off, size in ents:
        if nh == djb2(name):
            return body(d, off, size)
    return None


def table_ids(data, name, words):
    b = entry(data, name)
    count, = struct.unpack_from('<I', b)
    return {struct.unpack_from('<I', b, 4 + i * words * 4)[0] for i in range(count)}


def game_names():
    data = read_pack(DATA)
    loot = set()
    for name, words in (('weapon_table.zcfg', 0x2a), ('equipment_table.zcfg', 0x1f), ('item_table.zcfg', 0x13)):
        loot |= table_ids(data, name, words)
    b = entry(data, 'customizations.zfco')
    count, = struct.unpack_from('<I', b)
    tags = {struct.unpack_from('<I', b, 8 + i * 0x54 + 4)[0] for i in range(count)}
    b = entry(data, 'enemy_defs.zfed')
    count, = struct.unpack_from('<I', b)
    enemies = {struct.unpack_from('<I', b, 4 + i * 0x34c)[0] for i in range(count)}
    spawns = set()
    d, ents = data
    for nh, off, size in ents:
        if d[off + 4:off + 8] == b'ZFES':
            spawns |= {m.decode() for m in re.findall(rb'[A-Za-z0-9_]{4,}', body(d, off, size))}
    eplist = {m.decode('latin1') for m in re.findall(rb'[ -~]{3,}', entry(data, 'eplist.zfep'))}
    return loot, tags, enemies, spawns, eplist


# the packs each event needs (its art and fullscreen, plus the russian copy); the port server lists only these
# for the week's event, since every event pack holds files of the same names (event_fullscreen.bl2d, promo.blsp).
FAMILIES = [
    ['infestation_event_data.blpk', 'infestation_event_data.ru.blpk'],
    ['night_event_data_may.blpk'],
    ['outbreak_event_data.blpk', 'outbreak_event_data.ru.blpk'],
    ['suburbs_event_data_new.blpk', 'suburbs_event_data.ru.blpk'],
]
DRAFT_PACKS = {'outbreak_port': FAMILIES[2], 'suburbs_port': FAMILIES[3]}


def pack_family(name):
    for family in FAMILIES:
        if name in family:
            return family
    return [name]


def server_events():
    found = {}
    for path in sorted(glob.glob(os.path.join(PACKS, '*.blpk'))):
        d, ents = read_pack(path)
        for nh, off, size in ents:
            raw = d[off:off + size]
            if raw[:1] == b'{':
                j = json.loads(raw)
                j['port_packs'] = pack_family(os.path.basename(path))
                found[j['event']['event_id']] = j
    return found


def to_v5(j):
    ev = j['event']
    # version 3 kept the kill drops beside the currency; version 5 reads them from the currency.
    if 'enemy_kill' in ev and 'enemy_kill' not in ev['currency']:
        ev['currency']['enemy_kill'] = ev.pop('enemy_kill')
    ev['meta']['event_version'] = 5
    for key, text in TEXTS.get(ev['event_id'], {}).items():
        ev[key] = text

    def walk(x):
        if isinstance(x, dict):
            if x.get('loot_id') in SWAPS:
                x['loot_id'] = SWAPS[x['loot_id']]
            for v in x.values():
                walk(v)
        elif isinstance(x, list):
            for v in x:
                walk(v)
    walk(ev)
    return j


def check(j, names):
    loot, tags, enemies, spawns, eplist = names
    ev = j['event']
    problems = []

    def rewards(where, items):
        for r in items:
            ok = djb2(r['loot_id']) in (tags if r['type'] == 'customization' else loot)
            if not ok:
                problems.append('%s: unknown %s %s' % (where, r['type'], r['loot_id']))
    for c in ev['collection_rewards']:
        rewards('collection %d' % c['at'], c['rewards'])
        if c['num_rewards'] != len(c['rewards']):
            problems.append('collection %d: num_rewards %d for %d' % (c['at'], c['num_rewards'], len(c['rewards'])))
    if ev['collection_reward_count'] != len(ev['collection_rewards']):
        problems.append('collection_reward_count does not match')
    for t in ev['ranking_tiers']:
        if len(t['completion_rewards']) > 5:
            problems.append('ranking tier with more than 5 rewards (the game loops forever)')
        rewards('rank %d' % t['start_rank'], t['completion_rewards'])
    for t in ev.get('teams', {}).get('team_tiers', []):
        rewards('team %d' % t['team_start_rank'], t['rewards'])
    cur = ev['currency']
    for key, known in (('scavenge', spawns), ('enemy_kill', None)):
        drops = cur.get(key, [])
        if len(drops) > 32:
            problems.append('%s: more than 32 entries' % key)
        for x in drops:
            for n in x['name_list']:
                ok = djb2(n) in enemies if known is None else n in known
                if not ok:
                    problems.append('%s: unknown %s' % (key, n))
    if ev['episode']['name'] not in eplist:
        problems.append('episode not in eplist: ' + ev['episode']['name'])
    return problems


def main():
    names = game_names()
    events = {k: to_v5(v) for k, v in server_events().items()}
    for path in sorted(glob.glob(os.path.join(DRAFTS, '*.json'))):
        j = json.load(open(path))
        j['port_packs'] = DRAFT_PACKS[j['event']['event_id']]
        events[j['event']['event_id']] = j
    os.makedirs(OUT, exist_ok=True)
    bad = 0
    for event_id, j in sorted(events.items()):
        problems = check(j, names)
        for p in problems:
            print('%s: %s' % (event_id, p))
        bad += len(problems)
        with open(os.path.join(OUT, event_id + '.json'), 'w') as f:
            json.dump(j, f, indent=4)
        print('wrote %s (%s)' % (event_id, j['event']['name']))
    if bad:
        print('%d problems' % bad)


if __name__ == '__main__':
    main()
