-- Mark of Vergalid (item 87292) — Ashengate wing access token.
-- The fork consumed Marks inside its native custody writer; here the click is
-- intercepted before the cast and validated/converted into the mark ledger by
-- ConsumeAshengateMark (owner stamp + dz uuid + instance + event id).
function event_item_click_cast(e)
  local client = e.owner
  if not client or not client.valid then return 0 end
  if client:ConsumeAshengateMark(e.slot_id) then return 1 end
  client:Message(13, 'Only an earned Mark may be used here.')
  return 1
end
