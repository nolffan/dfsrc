#!/usr/bin/perl
# install -- copy the data of Delta Force: Black Hawk Down (with Team
# Sabre) from your own copy of the game into this directory.
#
#   ./linux-install.sh [options] [source...]      (Linux)
#   ./mac-install.command [options] [source...]   (macOS; or double-click it)
#
# A source is one of:
#   * a disc image: .iso, .bin, .img, .mdf, or the .cue of a .bin. Unpack a
#     .7z or a .zip first.
#   * a mounted disc (its mount point, e.g. /Volumes/DFBHD or
#     /media/<you>/DFBHD), or a folder with a copy of all the files of a disc.
#   * an installed game directory (the folder with resource.pff).
#   * a folder that holds disc images.
# You need the two discs, Delta Force: Black Hawk Down (USA) and Team Sabre
# (USA), or a game directory with both installed. Without sources, the
# script looks in this directory and in the mounted volumes (/Volumes,
# /media, /run/media, /mnt).
#
# Options:
#   --accept-different   copy a file of an installed game directory also when
#                        it is not the file of the US discs (a different
#                        release); the game can then fail
#   --check              write nothing: check the installed files only
#   --help               this text
#
# The script reads the files from the sources, checks the size and the
# SHA-256 of each one, and writes it into this directory (as <name>.part,
# renamed when it is correct). A file that is already correct stays. It
# writes nothing outside this directory. Needs perl with its core modules
# Digest::SHA and Compress::Raw::Zlib.
use strict;
use warnings;
use Digest::SHA;
use Compress::Raw::Zlib;
use File::Basename qw(dirname basename);
use Cwd qw(abs_path);

my $SELF = abs_path($0);
my $HERE = dirname($SELF);
my $NAME = basename($0);
chdir $HERE or die "$NAME: cannot go to $HERE: $!\n";

my ($accept, $checkonly) = (0, 0);
my @args;
for my $a (@ARGV) {
    if ($a eq '--help' || $a eq '-h') { help(); exit 0 }
    elsif ($a eq '--accept-different') { $accept = 1 }
    elsif ($a eq '--check') { $checkonly = 1 }
    elsif ($a =~ /^--/) { die "$NAME: unknown option $a (--help)\n" }
    else { push @args, $a }
}

sub help {
    open(my $f, '<', $SELF) or die;
    my $on = 0;
    while (<$f>) {
        $on = 1 if /^# install --/;
        last if $on && /^use strict/;
        if ($on) { s/^# ?//; print }
    }
}

# --- the data (after __END__) ------------------------------------------------
my (%disc, @src, @files, $variant);
{
    my $marker = 0;
    my $f;
    while (my $l = <DATA>) {
        chomp $l; $l =~ s/\r$//;
        if (!$marker) { $marker = 1 if $l eq '__DFSRC_INSTALL_DATA__'; next }
        if ($l =~ /^D (\S+) (\d+) (\S+)\t(.*)$/) {
            $disc{$1} = { id => $1, blocks => $2, label => $3, name => $4 };
        } elsif ($l =~ /^S (\d+) (\S+) (\d+) (\d+)\t(.*)$/) {
            $src[$1] = { id => $2, off => $3, size => $4, path => $5 };
        } elsif ($l =~ /^F (\d+) ([0-9a-f]{64}) (copy|is) (req|opt)\t([^\t]+)\t(.*)$/) {
            $f = { size => $1, sha => $2, kind => $3, need => $4, dest => $5,
                   names => [split /\|/, $6], ranges => [] };
            push @files, $f;
        } elsif ($l =~ /^R (\S+) (\d+) (\d+) (\d+) (\d+)$/) {
            push @{$f->{ranges}}, [$1, $2, $3, $4, $5];
        } elsif ($l =~ /^V (\S+)$/) {
            $variant = $1;
        } elsif ($l eq 'E' || $l =~ /^DFSRCINSTALL 1$/) {
        } else {
            die "$NAME: the data at the end of this script is damaged: $l\n";
        }
    }
    die "$NAME: no data at the end of this script\n" unless @files;
}

# --- this directory: the unpacked archive ------------------------------------
-f 'dfbhd.exe' && -f 'SHA256SUMS'
    or die "$NAME: $HERE is not the unpacked archive (no dfbhd.exe or SHA256SUMS)\n";

sub sha_file {
    my ($path, $limit) = @_;
    open(my $fh, '<:raw', $path) or return '';
    my $d = Digest::SHA->new(256);
    my $left = $limit;
    while (1) {
        my $want = 1 << 20;
        $want = $left if defined $left && $left < $want;
        last if defined $left && $want == 0;
        my $n = read($fh, my $buf, $want);
        last unless $n;
        $d->add($buf);
        $left -= $n if defined $left;
    }
    return $d->hexdigest;
}

sub correct {
    my ($f) = @_;
    return -f $f->{dest} && -s _ == $f->{size} && sha_file($f->{dest}) eq $f->{sha};
}

if ($checkonly) {
    my $bad = 0;
    for my $f (@files) {
        next if correct($f);
        next if $f->{need} eq 'opt' && !-e $f->{dest};
        print "   not correct: $f->{dest}\n"; $bad++;
    }
    print $bad ? "$bad files are missing or not correct\n" : "every file is correct\n";
    exit($bad ? 1 : 0);
}

# --- reading the sources -----------------------------------------------------

# a path, relative to $base, found without regard to case
sub ci_path {
    my ($base, $rel) = @_;
    my $p = $base;
    for my $c (split m{/}, $rel) {
        next if $c eq '' || $c eq '.';
        if ($c eq '..') { $p = dirname($p); next }
        if (-e "$p/$c") { $p = "$p/$c"; next }
        opendir(my $d, $p) or return undef;
        my ($m) = grep { lc($_) eq lc($c) } readdir($d);
        closedir($d);
        return undef unless defined $m;
        $p = "$p/$m";
    }
    return $p;
}

# A disc image: its 2048-byte user data, from any of the sector formats.
sub open_image {
    my ($path) = @_;
    my $data = $path;
    if ($path =~ /\.cue$/i) {
        open(my $c, '<', $path) or return undef;
        my $text = do { local $/; <$c> };
        my ($bin) = $text =~ /^\s*FILE\s+"([^"]+)"/mi;
        return undef unless defined $bin && $text =~ /TRACK\s+0?1\s+MODE1\/(2352|2048)/i;
        $data = ci_path(dirname($path), $bin);
        return undef unless defined $data;
    }
    open(my $fh, '<:raw', $data) or return undef;
    my $size = -s $fh;
    read($fh, my $head, 16);
    my $img = { path => $path, fh => $fh, sector => 2048, skip => 0 };
    if (length($head) == 16 && substr($head, 0, 12) eq "\x00" . ("\xff" x 10) . "\x00") {
        $img->{sector} = ($size % 2352 == 0) ? 2352 : ($size % 2448 == 0) ? 2448 : 2352;
        $img->{skip} = ord(substr($head, 15, 1)) == 2 ? 24 : 16;
    }
    return $img;
}

sub image_read {          # (image, offset, length) -> bytes of the user data
    my ($img, $off, $n) = @_;
    my $fh = $img->{fh};
    if ($img->{sector} == 2048) {
        seek($fh, $off, 0) or return undef;
        my $got = read($fh, my $buf, $n);
        return (defined $got && $got == $n) ? $buf : undef;
    }
    my $out = '';
    while ($n > 0) {
        my $sec = int($off / 2048);
        my $in = $off % 2048;
        my $take = 2048 - $in;
        $take = $n if $n < $take;
        seek($fh, $sec * $img->{sector} + $img->{skip} + $in, 0) or return undef;
        my $got = read($fh, my $buf, $take);
        return undef unless defined $got && $got == $take;
        $out .= $buf;
        $off += $take; $n -= $take;
    }
    return $out;
}

sub image_volume {        # (label, blocks) of the ISO 9660 file system
    my ($img) = @_;
    my $pvd = image_read($img, 16 * 2048, 2048);
    return () unless defined $pvd && substr($pvd, 1, 5) eq 'CD001' && ord($pvd) == 1;
    my $label = substr($pvd, 40, 32);
    $label =~ s/\s+$//;
    return ($label, unpack('V', substr($pvd, 80, 4)));
}

# the files of a disc that the install reads
my %used;
for my $f (@files) { $used{$_->[3]} = 1 for @{$f->{ranges}} }

my (%image, %mounted, @gamedirs);

sub add_image {
    my ($p) = @_;
    my $img = open_image($p) or do { print "   $p: not read\n"; return };
    my ($label, $blocks) = image_volume($img);
    unless (defined $label) { print "   $p: not a disc image\n"; return }
    for my $d (values %disc) {
        if ($label eq $d->{label} && $blocks == $d->{blocks}) {
            if (!$image{$d->{id}}) {
                $image{$d->{id}} = $img;
                print "   $p: $d->{name}\n";
            }
            return;
        }
    }
    print "   $p: not a disc of this release ($label, $blocks blocks)\n";
}

sub add_dir {
    my ($dir, $quiet) = @_;
    my $any = 0;
    # a mounted disc, or a copy of its files
    for my $d (values %disc) {
        next if $mounted{$d->{id}};
        my %paths;
        my $ok = 1;
        for my $k (keys %used) {
            next unless $src[$k]{id} eq $d->{id};
            my $p = ci_path($dir, $src[$k]{path});
            if (!defined $p || !-f $p) { $ok = 0; last }
            $paths{$k} = $p;
        }
        if ($ok && %paths) {
            $mounted{$d->{id}} = \%paths;
            print "   $dir: $d->{name} (mounted)\n";
            $any = 1;
        }
    }
    # an installed game (not this directory)
    if ($dir ne $HERE && defined ci_path($dir, 'resource.pff')) {
        push @gamedirs, $dir;
        print "   $dir: an installed game directory\n";
        $any = 1;
    }
    # disc images in it
    if (opendir(my $dh, $dir)) {
        my @imgs = sort grep { /\.(iso|cue|bin|img|mdf)$/i && -f "$dir/$_" && (/\.cue$/i || -s "$dir/$_" > (1 << 20)) } readdir($dh);
        closedir($dh);
        # a .bin that a .cue names is read through the .cue
        my %cued = map { lc $_ => 1 } grep { /\.cue$/i } @imgs;
        for my $n (@imgs) {
            (my $stem = $n) =~ s/\.[^.]+$//;
            next if $n =~ /\.bin$/i && $cued{lc "$stem.cue"};
            add_image("$dir/$n");
            $any = 1;
        }
    }
    print "   $dir: no disc, disc image or game found\n" unless $any || $quiet;
}

print "== looking for your copy of the game\n";
if (@args) {
    for my $a (@args) {
        if (-d $a) { add_dir(abs_path($a), 0) }
        elsif (-f $a) {
            if ($a =~ /\.(7z|zip|rar)$/i) { print "   $a: unpack it first (it holds the disc image)\n" }
            else { add_image($a) }
        }
        else { print "   $a: not found\n" }
    }
} else {
    add_dir($HERE, 1);
    my @vols = (glob('/Volumes/*'), glob('/media/*'), glob('/media/*/*'),
                glob('/run/media/*/*'), glob('/mnt/*'));
    for my $v (@vols) {
        next unless -d $v && -r $v;
        next unless defined ci_path($v, 'DFBHD') || defined ci_path($v, 'DFBHDTS');
        add_dir($v, 1);
    }
}

# --- writing the files -------------------------------------------------------

# The bytes of a file from a disc (image or mounted), to $sink.
sub disc_bytes {
    my ($f, $sink) = @_;
    for my $r (@{$f->{ranges}}) {
        my ($id, $off, $n, $k, $foff) = @$r;
        while ($n > 0) {
            my $take = $n < (1 << 20) ? $n : (1 << 20);
            my $buf;
            if ($image{$id}) {
                $buf = image_read($image{$id}, $off, $take);
            } else {
                open(my $fh, '<:raw', $mounted{$id}{$k}) or return 0;
                seek($fh, $foff, 0);
                my $got = read($fh, $buf, $take);
                $buf = undef unless defined $got && $got == $take;
                close($fh);
            }
            return 0 unless defined $buf;
            $sink->($buf);
            $off += $take; $foff += $take; $n -= $take;
        }
    }
    return 1;
}

# An InstallShield file: chunks, each a 16-bit length and a raw deflate stream.
sub inflater {
    my ($out) = @_;
    my $buf = '';
    my $bad = 0;
    my $feed = sub {
        my ($b) = @_;
        if (!defined $b) {       # the end
            $bad = 1 if length $buf;
            return;
        }
        $buf .= $b;
        while (length($buf) >= 2) {
            my $n = unpack('v', $buf);
            last if length($buf) < 2 + $n;
            my $chunk = substr($buf, 2, $n);
            substr($buf, 0, 2 + $n) = '';
            my ($z) = Compress::Raw::Zlib::Inflate->new(-WindowBits => -MAX_WBITS(),
                                                         -Bufsize => 65536);
            my $o;
            my $st = $z->inflate($chunk, $o);
            if ($st != Z_STREAM_END) { $bad = 1; return }
            $out->($o);
        }
    };
    return ($feed, sub { $bad });
}

sub write_from {          # (file, source kind) -> 1 written, 0 not
    my ($f, $how, $dir) = @_;
    my $part = "$f->{dest}.part";
    my $dd = dirname($f->{dest});
    mkdir $dd unless -d $dd;
    open(my $out, '>:raw', $part) or die "$NAME: cannot write $part: $!\n";
    my $d = Digest::SHA->new(256);
    my $size = 0;
    my $write = sub { print $out $_[0]; $d->add($_[0]); $size += length $_[0] };
    my $ok;
    my $whole = 0;
    if ($how eq 'disc') {
        if ($f->{kind} eq 'is') {
            my ($feed, $bad) = inflater($write);
            $ok = disc_bytes($f, $feed);
            $feed->(undef);
            $ok = 0 if $bad->();
        } else {
            $ok = disc_bytes($f, $write);
        }
    } else {
        # an installed game: the file by its name (the first $f->{size}
        # bytes: a mounted disc gives the movies a false, larger size)
        open(my $in, '<:raw', $dir) or return 0;
        my $left = $f->{size};
        $ok = 1;
        while ($left > 0) {
            my $n = read($in, my $buf, $left < (1 << 20) ? $left : (1 << 20));
            last unless $n;
            $write->($buf); $left -= $n;
        }
        if ($accept && $size == $f->{size} && $d->clone->hexdigest ne $f->{sha}) {
            # a different file: all of it, not only the first bytes
            while (my $n = read($in, my $buf, 1 << 20)) { $write->($buf) }
            $whole = 1;
        }
        close($in);
    }
    close($out) or die "$NAME: cannot write $part: $!\n";
    my $sha = $d->hexdigest;
    if ($ok && $size == $f->{size} && $sha eq $f->{sha}) {
        rename($part, $f->{dest}) or die "$NAME: cannot rename $part: $!\n";
        return 1;
    }
    if ($how eq 'dir' && $accept && $size >= $f->{size}) {
        rename($part, $f->{dest}) or die "$NAME: cannot rename $part: $!\n";
        print "   warning: $f->{dest} is not the file of the US discs (--accept-different)\n";
        return 2;
    }
    unlink $part;
    return 0;
}

print "== writing the files into $HERE\n";
my ($written, $kept, $different, @missing, @optional) = (0, 0, 0);
for my $f (sort { $a->{ranges}[0][0] cmp $b->{ranges}[0][0]
                  || $a->{ranges}[0][1] <=> $b->{ranges}[0][1] } @files) {
    if (correct($f)) { $kept++; next }
    my $id = $f->{ranges}[0][0];
    my $done = 0;
    if ($image{$id} || $mounted{$id}) {
        $done = write_from($f, 'disc');
        print "   $f->{dest}: not correct on the disc ($disc{$id}{name}): the disc or image is damaged\n"
            unless $done;
    }
    if (!$done) {
        DIR: for my $g (@gamedirs) {
            for my $n (@{$f->{names}}) {
                my $p = ci_path($g, $n);
                next unless defined $p && -f $p;
                $done = write_from($f, 'dir', $p);
                last DIR if $done;
                print "   $p: not the file of the US discs\n";
            }
        }
    }
    if ($done) {
        $written++;
        $different++ if $done == 2;
        print "   $f->{dest}\n";
    } elsif ($f->{need} eq 'opt') {
        push @optional, $f->{dest};
    } else {
        push @missing, $f->{dest};
    }
}

print "   $written files written, $kept already correct\n";
if (@optional) {
    print "   not found: @optional\n";
    print "   (the movies; the game plays without them)\n";
}
if (@missing) {
    print "\nerror: these files are missing:\n";
    print "   $_\n" for @missing;
    print "Give the two discs (or their images) of Delta Force: Black Hawk Down (USA)\n";
    print "and Team Sabre (USA), or a game directory with both installed.\n";
    print "See --help and INSTALL.md.\n";
    exit 1;
}
print "\nThe game is installed in $HERE.\n";
print "Some files are not those of the US discs: the game can fail.\n" if $different;
if (defined $variant && $variant eq 'legacy') {
    print "This is a legacy build (the retail game): it needs the Black Hawk Down disc\n";
    print "in a drive, and the letter of that drive in assets.cd (for example D:).\n";
}
if ($^O eq 'darwin') {
    print "Start dfbhd.exe with CrossOver (or another Wine): see INSTALL.md.\n";
} else {
    print "Start it with ./linux-run.sh (Wine), or with dfbhd.exe on Windows.\n";
}
exit 0;
__END__
