#!/usr/bin/php-cgi
<?php
header("Content-Type: text/html");
echo "<h1>🔍 Environment Variables</h1>";
echo "<table border='1'>";
echo "<tr><th>Variable</th><th>Value</th></tr>";
foreach ($_SERVER as $key => $value) {
    echo "<tr><td>$key</td><td>" . htmlspecialchars($value) . "</td></tr>";
}
echo "</table>";
?>
