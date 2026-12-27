# Named exactly as the NPC (fork fix F122): as #a_savage_drogan_spider.pl it never loaded.
# NPC: Droga Mobs
# Angelox

sub EVENT_COMBAT{
    quest::emote("quickly skitters towards its prey.");
}

sub EVENT_DEATH_COMPLETE{
  quest::emote("'s corpse explodes in a large spray of ichor as it is squashed for good..");
 }

# Droga Mobs
