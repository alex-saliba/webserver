#!/usr/bin/php-cgi
<?php
header("Content-Type: text/html");

echo "<!DOCTYPE html>";
echo "<html><head><title>PHP CGI Test</title></head>";
echo "<body>";

phpinfo();
echo "</body></html>";
?>
