#!/usr/bin/perl
# floors.pl PREFIX [T K NLEX NEXP NFS NBODY MOPS MACTOKS]
# Per stage: measured bytes and operations, the removable control traffic, and the two floors of the record's README.
# PREFIX.report.tsv, PREFIX.stagebuf.tsv, PREFIX.rtns and PREFIX.kinds come from memtrace and analyze.
use strict; use warnings;
my ($p, $T, $K, $NLEX, $NEXP, $NFS, $NBODY, $MOPS, $MACTOKS) = @ARGV;
my @names = qw(READ LEX INTERN PP STRUCT FILE_SCOPE FUNC_BODY ENCODE ELF_WRITE START);
my %idx; @idx{@names} = (0..9);
my (%m, %buf, %cls, %calls, %rt);
open(my $f, '<', "$p.report.tsv") or die; <$f>; <$f>;
while (<$f>) { last if !/\S/; my @c = split /\t/; next if !defined $idx{$c[0]}; $m{$c[0]} = {loads=>$c[1], lb=>$c[2], stores=>$c[3], sb=>$c[4], l1=>$c[16], l2=>$c[17]}; }
close($f);
open($f, '<', "$p.stagebuf.tsv") or die; <$f>;
while (<$f>) { chomp; my @c = split /\t/; $buf{$c[0]}{$c[1]} = {lb=>$c[2], sb=>$c[3], ur=>$c[6], uw=>$c[7], l1=>$c[11], l2=>$c[12], loads=>$c[14], stores=>$c[15]}; }
close($f);
open($f, '<', "$p.rtns") or die;
while (<$f>) { my @c = split; my $s = $names[$c[1]]; my $k = $cls{$s}{$c[2]} //= [0,0,0,0]; $k->[$_] += $c[4+$_] for 0..3; if ($c[2] == 4) { my $r = $rt{$c[0]} //= [0,0]; $r->[0] += $c[4]; $r->[1] += $c[5]; } }
close($f);
open($f, '<', "$p.kinds") or die;
while (<$f>) { next if /^#/; my @c = split; $calls{$names[$c[0]]} = {calls=>$c[1]+$c[2], rets=>$c[3], push=>$c[4], pop=>$c[5]}; }
close($f);
sub b { my ($s, $n, $k) = @_; return ($buf{$s}{$n} // {})->{$k} // 0; }
sub mb { return sprintf('%.2f', $_[0] / 1e6); }
my $src = '->src=src_arena=src_arena_raw';
# Text the lexer and the skipped-group scanner should load: each skipped byte once, each active byte twice (the block and its
# one-byte-shifted twin).  Without a census (no T) the measured loads stay.
my %redundant_l = (); my %redundant_n = ();
if (defined $T) {
    my $want = $K + 2 * ($T - $K);
    my $have = b('LEX', $src, 'lb') + b('LEX', '->l2_idents', 'lb');
    $redundant_l{LEX} = $have > $want ? $have - $want : 0;
    $redundant_n{LEX} = int($redundant_l{LEX} / 64);
}
my $nl = $rt{wf_pp_count_newlines_avx512} // [0,0];
$redundant_l{PP} = $nl->[1]; $redundant_n{PP} = $nl->[0];
print "## measured, control traffic and floors per stage ($p)\n";
print join("\t", qw(stage load_MB store_MB loads stores stack_load_MB stack_store_MB stack_loads stack_stores calls pushes pops scalar_load_MB scalar_store_MB scalar_loads scalar_stores const_load_MB const_loads text_reread_MB practical_load_MB practical_store_MB practical_loads practical_stores info_load_MB info_store_MB)), "\n";
my %tot;
for my $s (@names[0..8]) {
    my $M = $m{$s}; my $st = $cls{$s}{1} // [0,0,0,0]; my $ro = $cls{$s}{2} // [0,0,0,0]; my $c = $calls{$s};
    # ENCODE's stack traffic is the 16-wide flush staging whole registers of encodings (33 B a store): payload, so it stays.
    my $stk = $s eq 'ENCODE' ? [0,0,0,0] : $st; my $ret = $s eq 'ENCODE' ? 0 : $c->{calls};
    my ($el, $es, $enl, $ens) = (b($s,'eng.(small fields)','lb'), b($s,'eng.(small fields)','sb'), b($s,'eng.(small fields)','loads'), b($s,'eng.(small fields)','stores'));
    # Vector constants: image loads in the three text stages, where they are whole-register tables; elsewhere they are data-indexed lookups and stay.
    my ($cl, $cn) = ($s eq 'LEX' || $s eq 'INTERN' || $s eq 'PP') ? ($ro->[1], $ro->[0]) : (0, 0);
    my $rl = $redundant_l{$s} // 0; my $rn = $redundant_n{$s} // 0;
    my $pl = $M->{lb} - $stk->[1] - $el - $cl - $rl + 8 * $ret + $es;
    my $ps = $M->{sb} - $stk->[3] + 8 * $ret;
    my $pnl = $M->{loads} - $stk->[0] - $enl - $cn - $rn + $ret + $ens;
    my $pns = $M->{stores} - $stk->[2] + $ret;
    my ($il, $is) = ('', '');
    if (defined $T) {
        my $ids = b('INTERN', '->tile.alt_data=tile.buf1_data', 'sb') / 4;
        my $tabs_w = 0; my $tabs_r = 0;
        for my $n (keys %{$buf{$s}}) { next if $n =~ /^\[stack\]|^eng\.\(small|^file:|^static:|^tile\.|^lazy_tile\.|^->tile|^->src=|^eng\.mops|^->text/; $tabs_w += $buf{$s}{$n}{uw}; $tabs_r += $buf{$s}{$n}{ur}; }
        if ($s eq 'READ') { ($il, $is) = (0, 0); }
        if ($s eq 'LEX') { ($il, $is) = ($T, 6 * $NLEX); }
        if ($s eq 'INTERN') { ($il, $is) = (b($s, $src, 'ur') + 12 * $ids, 4 * $ids + $tabs_w); }
        if ($s eq 'PP') { ($il, $is) = (6 * $NLEX + 5 * $MACTOKS, 5 * $NEXP); }
        if ($s eq 'STRUCT') { ($il, $is) = ($NEXP, 2 * $NEXP + 6 * $NEXP / 8); }
        if ($s eq 'FILE_SCOPE') { ($il, $is) = (7 * $NFS + $tabs_r, $tabs_w); }
        if ($s eq 'FUNC_BODY') { ($il, $is) = (7 * $NBODY + $tabs_r, 8 * $MOPS + $tabs_w); }
        if ($s eq 'ENCODE') { ($il, $is) = (8 * $MOPS + b($s, '->text', 'uw'), b($s, '->text', 'uw') + $tabs_w); }
        if ($s eq 'ELF_WRITE') { ($il, $is) = ($tabs_r + b($s, '->text', 'ur'), $tabs_w + b($s, '->text', 'uw')); }
        $tot{il} += $il; $tot{is} += $is; ($il, $is) = (mb($il), mb($is));
    }
    my @row = ($M->{lb}, $M->{sb}, $M->{loads}, $M->{stores}, $st->[1], $st->[3], $st->[0], $st->[2], $c->{calls}, $c->{push}, $c->{pop}, $el, $es, $enl, $ens, $cl, $cn, $rl, $pl, $ps, $pnl, $pns);
    $tot{$_} += $row[$_] for 0..$#row;
    print join("\t", $s, mb($row[0]), mb($row[1]), @row[2,3], mb($row[4]), mb($row[5]), @row[6..10], mb($row[11]), mb($row[12]), @row[13,14], mb($row[15]), $row[16], mb($row[17]), mb($row[18]), mb($row[19]), @row[20,21], $il, $is), "\n";
}
print join("\t", 'TOTAL', mb($tot{0}), mb($tot{1}), @tot{2,3}, mb($tot{4}), mb($tot{5}), @tot{6..10}, mb($tot{11}), mb($tot{12}), @tot{13,14}, mb($tot{15}), $tot{16}, mb($tot{17}), mb($tot{18}), mb($tot{19}), @tot{20,21}, defined $T ? (mb($tot{il}), mb($tot{is})) : ('', '')), "\n";
