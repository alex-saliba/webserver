#!/usr/bin/php-cgi
<?php
header("Content-Type: text/html");
echo "<h1>�� Upload Test</h1>";

if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    echo "<h2>Upload Information:</h2>";
    echo "<p>Content-Type: " . ($_SERVER['CONTENT_TYPE'] ?? 'None') . "</p>";
    echo "<p>Content-Length: " . ($_SERVER['CONTENT_LENGTH'] ?? 'None') . "</p>";
    
    $input = file_get_contents('php://input');
    echo "<p>Data received: " . strlen($input) . " bytes</p>";
    
    if (strlen($input) > 0) {
        echo "<h3>First 200 characters:</h3>";
        echo "<pre>" . htmlspecialchars(substr($input, 0, 200)) . "</pre>";
    }
} else {
    echo "<form method='POST' enctype='multipart/form-data'>";
    echo "File: <input name='file' type='file'><br>";
    echo "Description: <input name='desc' type='text'><br>";
    echo "<input type='submit' value='Upload'>";
    echo "</form>";
}
?>
