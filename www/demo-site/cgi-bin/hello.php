#!/usr/bin/php-cgi
<?php
header("Content-Type: text/html");

echo "<!DOCTYPE html>";
echo "<html><head><title>PHP CGI Test</title></head>";
echo "<body>";
echo "<h1>✅ PHP CGI fonctionne !</h1>";
echo "<p>Méthode: " . $_SERVER['REQUEST_METHOD'] . "</p>";
echo "<p>Script: " . $_SERVER['SCRIPT_NAME'] . "</p>";
echo "<p>Query: " . ($_SERVER['QUERY_STRING'] ?? 'aucune') . "</p>";
echo "<p>Host: " . ($_SERVER['HTTP_HOST'] ?? 'inconnu') . "</p>";
echo "<p>Timestamp: " . date('Y-m-d H:i:s') . "</p>";

if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    echo "<h2>Données POST:</h2>";
    echo "<pre>" . file_get_contents('php://input') . "</pre>";
}

echo "</body></html>";
?>
