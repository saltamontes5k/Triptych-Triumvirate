# Master_of_Ceremonies (151064) -- Bazaar seasonal event host.
#
# Account access 150+ can hail him to list the seasonal event content flags
# and toggle each one on or off. Toggles go through quest::set_content_flag(),
# which persists the flag to content_flags and broadcasts the content-flag
# reload to world and every zone.
#
# Deliberately limited to the seasonal flags below: non-seasonal content
# flags (don_nest_unlocked, NMS, Retribution, legacy_duplicate) are not
# exposed, and lower-access clients cannot change anything even if they say
# the same toggle phrases.

use strict;
use warnings;

our ($client, $npc, $text, $name, $status);

my $GM_ACCESS = 150;

my @SEASONAL_EVENTS = (
    {
        flag    => 'peq_halloween',
        name    => 'Nights of the Dead (Halloween)',
        aliases => [ 'halloween', 'nights of the dead', 'nights of the dead (halloween)', 'notd' ],
    },
    {
        flag    => 'frostfell',
        name    => 'Frostfell',
        aliases => [ 'frostfell winter', 'frostfell winter event' ],
    },
    {
        flag    => 'erollisiday',
        name    => 'Erollisi Day',
        aliases => [ 'erollisi', 'valentine', 'valentines', 'valentines day' ],
    },
    {
        flag    => 'eq_easter',
        name    => 'Easter',
        aliases => [ 'easter event' ],
    },
    {
        flag    => 'eq_anniversary',
        name    => 'EverQuest Anniversary',
        aliases => [ 'anniversary', 'everquest anniversary', 'eq anniversary' ],
    },
    {
        flag    => 'april_fools',
        name    => "Bristlebane's Mischief (April Fools)",
        aliases => [ 'april fools', 'april fools event', 'bristlebane', 'bristlebane\'s mischief', 'bristlebane\'s mischief (april fools)' ],
    },
);

sub _is_event_gm {
    my ($c) = @_;
    return ($c && $c->Admin() >= $GM_ACCESS) ? 1 : 0;
}

sub _find_seasonal_event {
    my ($message) = @_;
    return undef unless defined $message;
    my $needle = lc($message);
    $needle =~ s/^\s+//;
    $needle =~ s/\s+$//;
    $needle =~ s/^toggle\s+//;
    $needle =~ s/\s+/ /g;
    return undef unless length $needle;
    foreach my $event (@SEASONAL_EVENTS) {
        return $event if $needle eq lc($event->{flag});
        return $event if $needle eq lc($event->{name});
        foreach my $alias (@{$event->{aliases}}) {
            return $event if $needle eq lc($alias);
        }
    }
    return undef;
}

sub _event_status {
    my ($event) = @_;
    return quest::is_content_flag_enabled($event->{flag}) ? 'ON' : 'OFF';
}

sub _show_calendar {
    my ($c) = @_;
    plugin::Whisper('Greetings, ' . $c->GetCleanName() . '. The seasonal calendar answers to your station (access ' . $c->Admin() . ').');
    plugin::Whisper('Click an event below to toggle it on or off:');
    foreach my $event (@SEASONAL_EVENTS) {
        my $status  = _event_status($event);
        my $command = 'toggle ' . $event->{flag};
        my $label   = '[' . $event->{name} . ': ' . $status . ']';
        plugin::Whisper(quest::saylink($command, 1, $label));
    }
    plugin::Whisper("You can also say 'toggle <flag>' directly (for example, 'toggle peq_halloween').");
}

sub _toggle_seasonal_event {
    my ($c, $event) = @_;
    my $was_on = quest::is_content_flag_enabled($event->{flag}) ? 1 : 0;
    my $new_on = $was_on ? 0 : 1;
    quest::set_content_flag($event->{flag}, $new_on);
    my $state = $new_on ? 'ENABLED' : 'DISABLED';
    plugin::Whisper($event->{name} . ' (' . $event->{flag} . ") is now $state.");
    $c->Message(15, '[Seasonal Events] ' . $c->GetCleanName() . ' turned ' . $event->{name} . " $state.");
}

sub EVENT_SAY {
    my $event = _find_seasonal_event($text);
    if ($event) {
        if (!_is_event_gm($client)) {
            plugin::Whisper("Only a realm steward with access $GM_ACCESS or higher may change the seasonal calendar, $name.");
            return;
        }
        _toggle_seasonal_event($client, $event);
        return;
    }

    if ($text =~ /hail/i) {
        if (_is_event_gm($client)) {
            _show_calendar($client);
        }
        else {
            plugin::Whisper("Well met, $name. I keep Norrath's seasonal festivals and holiday events. Only the realm's stewards may alter the calendar, but the festivities are open to all when they are live.");
        }
        return;
    }

    if (_is_event_gm($client) && $text =~ /^\s*(?:seasonal\s+events|seasonal\s+calendar|events|calendar)\s*$/i) {
        _show_calendar($client);
        return;
    }

    if ($text =~ /season|festival|holiday|event/i) {
        if (_is_event_gm($client)) {
            _show_calendar($client);
        }
        else {
            plugin::Whisper("I oversee Norrath's seasonal events: Nights of the Dead, Frostfell, Erollisi Day, Easter, the EverQuest Anniversary, and Bristlebane's April Fools mischief.");
        }
    }
}

1;