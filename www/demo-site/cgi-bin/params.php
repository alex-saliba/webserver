#!/usr/bin/php-cgi
<?php
header("Content-Type: application/json");

$response = [
    'method' => $_SERVER['REQUEST_METHOD'],
    'get_params' => $_GET,
    'post_data' => null,
    'headers' => [],
    'environment' => []
];

// Récupérer les données POST
if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    $raw_post = file_get_contents('php://input');
    $response['post_data'] = $raw_post;
    
    // Parser form data si c'est le bon type
    if (strpos($_SERVER['CONTENT_TYPE'] ?? '', 'application/x-www-form-urlencoded') !== false) {
        parse_str($raw_post, $parsed);
        $response['parsed_post'] = $parsed;
    }
}

// Headers importants
foreach ($_SERVER as $key => $value) {
    if (strpos($key, 'HTTP_') === 0) {
        $response['headers'][substr($key, 5)] = $value;
    }
    if (in_array($key, ['CONTENT_TYPE', 'CONTENT_LENGTH', 'REQUEST_METHOD', 'QUERY_STRING'])) {
        $response['environment'][$key] = $value;
    }
}

echo json_encode($response, JSON_PRETTY_PRINT);
?>