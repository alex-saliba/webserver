#!/usr/bin/php-cgi
<?php
header("Content-Type: text/html");
echo "<h1>📤 POST Test</h1>";
echo "<h2>Method: " . $_SERVER['REQUEST_METHOD'] . "</h2>";

if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    echo "<h3>POST Data:</h3>";
    $input = file_get_contents('php://input');
    echo "<pre>" . htmlspecialchars($input) . "</pre>";
    
    if (!empty($_POST)) {
        echo "<h3>Parsed POST:</h3>";
        foreach ($_POST as $key => $value) {
            echo "<p>$key = $value</p>";
        }
    }
} else {
    echo "<form method='POST'>";
    echo "Name: <input name='name' type='text'><br>";
    echo "Email: <input name='email' type='email'><br>";
    echo "<input type='submit' value='Send'>";
    echo "</form>";
}
?>
