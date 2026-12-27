# F122. Each of the six ancestors has a distinct AA and two trophy tasks.
# Pass the actual client and trade instances. Do not depend on plugin globals.
sub drakkin_eligible {
  my ($c, $line, $rank) = @_;
  return $rank >= 1 && $rank <= 15 &&
    $c->GetDrakkinHeritage() == $line->{heritage} &&
    $c->GetLevel() >= 5 * $rank && $c->GetAA($line->{first}) == $rank - 1;
}

sub drakkin_grant_rank {
  my ($c, $line, $rank, $message) = @_;
  return unless drakkin_eligible($c, $line, $rank);
  $c->GrantAlternateAdvancementAbility($line->{aa}, $rank, 1);
  if ($c->GetAA($line->{first}) == $rank) {
    quest::ding();
    quest::say($message);
  } else {
    quest::say("The breath will not settle yet. Ask me to [receive] it again later.");
  }
}

sub drakkin_trade {
  my ($c, $line, $items, @instances) = @_;
  for my $inst (@instances) {
    next unless $inst && $inst->GetTaskDeliveredCount() > 0;
    my $id = $inst->GetID();
    my $rank = $id == 64103 ? 14 : $id == 64104 ? 15 : 0;
    next unless $rank && drakkin_eligible($c, $line, $rank);
    next unless quest::istaskcompleted($line->{xiv} + $rank - 14);
    next unless plugin::check_handin($items, $id => 1);
    drakkin_grant_rank($c, $line, $rank, $line->{$rank});
    last;
  }
  plugin::return_items($items);
}
1;
