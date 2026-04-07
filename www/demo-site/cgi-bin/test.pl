#!/usr/bin/env perl
use strict;
use warnings;
use CGI;

my $cgi = CGI->new;
print $cgi->header('text/html');

if ($cgi->request_method eq 'POST') {
    print "<h1>POST Request</h1>\n";
    print "<pre>\n";
    foreach my $key ($cgi->param) {
        print "$key = " . $cgi->param($key) . "\n";
    }
    print "</pre>\n";
} else {
    print "<h1>GET Request</h1>\n";
    print "<pre>\n";
    foreach my $key ($cgi->param) {
        print "$key = " . $cgi->param($key) . "\n";
    }
    print "</pre>\n";
}

print <<'END_FORM';
<form method="post">
    <input type="text" name="name" placeholder="Enter your name">
    <input type="submit" value="Submit via POST">
</form>
END_FORM
