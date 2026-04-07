#!/usr/bin/perl
# print "Content-Type: text/html

# ";
# print "<h1>Hello from Perl CGI!</h1>
# ";
#!/usr/bin/perl
use strict;
use warnings;
use POSIX qw(strftime); # Used for formatting the date

# 1. Send the HTTP header
# The double newline is crucial to separate headers from the body.
print "Content-Type: text/html\n\n";

# 2. Get environment variables provided by the web server
# The defined-or operator '//' is used as a direct equivalent to PHP's null coalescing operator '??'
my $request_method = $ENV{'REQUEST_METHOD'} // 'N/A';
my $script_name    = $ENV{'SCRIPT_NAME'}    // 'N/A';
my $query_string   = $ENV{'QUERY_STRING'}   // 'aucune';
my $http_host      = $ENV{'HTTP_HOST'}      // 'inconnu';
my $timestamp      = strftime "%Y-%m-%d %H:%M:%S", localtime;

# 3. Print the main HTML content using a "here document" for readability
print <<"HTML";
<!DOCTYPE html>
<html><head><title>Perl CGI Test</title></head>
<body>
<h1>✅ Perl CGI fonctionne !</h1>
<p>Méthode: $request_method</p>
<p>Script: $script_name</p>
<p>Query: $query_string</p>
<p>Host: $http_host</p>
<p>Timestamp: $timestamp</p>
HTML

# 4. Handle POST requests, similar to reading from 'php://input'
if ($request_method eq 'POST') {
    my $post_data;
    # Read the raw POST data from standard input, using the content length
    read(STDIN, $post_data, $ENV{'CONTENT_LENGTH'});

    print "<h2>Données POST:</h2>\n";
    print "<pre>$post_data</pre>\n";
}

# 5. Print the closing HTML
print "</body></html>\n";