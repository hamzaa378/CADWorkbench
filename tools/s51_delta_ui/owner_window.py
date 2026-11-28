"""Pure selection policy for process-filtered Win32 EnumWindows rows.
The caller must enumerate only the CAD process. A caption is not identity.
Use a native handle and expected owner ancestry; never select a foreign sibling.
"""
from windows_base import normalize, Blocked

def owned_match(rows, title, parent, *, exclude=(), native_file=False):
    by_handle = {r['handle']: r for r in rows}
    if len(by_handle) != len(rows) or parent not in by_handle:
        raise Blocked('Parent HWND is not uniquely observable')
    def under(row):
        seen = {row['handle']}
        owner = row.get('owner', 0)
        while owner:
            if owner in seen: raise Blocked('Cyclic owner chain')
            if owner == parent: return True
            seen.add(owner)
            owner = by_handle.get(owner, {}).get('owner', 0)
        return False
    candidates = [r for r in rows if r['handle'] != parent and r['handle'] not in exclude
                  and normalize(r['title']) == normalize(title) and under(r)]
    if native_file:
        candidates = [r for r in candidates if r.get('class') == '#32770']
    if len(candidates) > 1:
        raise Blocked('Ambiguous owned dialog: '+title)
    return candidates[0] if candidates else None
