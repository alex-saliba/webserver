<?php
if ($_SERVER['REQUEST_METHOD'] === 'GET') {
    echo "<h1>GET Request</h1>";
    echo "<pre>";
    print_r($_GET);
    echo "</pre>";
} else {
    echo "<h1>GET Request</h1>";
    echo "<pre>";
    print_r($_GET);
    echo "</pre>";
}
?>

<form method="GET">
    <input type="text" name="name" placeholder="Enter your name">
    <input type="submit" value="Submit via POST">
</form>
