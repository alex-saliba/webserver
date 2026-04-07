<?php
// Set a long or infinite execution time for CLI scripts
// Note: This may not work on shared web hosting
set_time_limit(0);

echo "Starting infinite loop. Press Ctrl+C to stop.\n";

// This loop will run forever
while (true) {
    // Action to perform in the loop
    echo "Looping at: " . date('Y-m-d H:i:s') . "\n";

    // Pause the script for 1 second to prevent 100% CPU usage
    sleep(1);
}

// This line will never be reached
echo "Loop finished.";
?>