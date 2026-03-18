<?php
// FILE: running_bag.php
// --------------------------------------------------------------------
// This file handles the User Interface for the phone AND the Logic for the ESP32.
// It saves data to a simple text file (bag_data.json) so no database is needed.
// --------------------------------------------------------------------

$dataFile = 'bag_data.json';

// 1. INITIALIZE DATA (If file doesn't exist yet)
if (!file_exists($dataFile)) {
    $initialData = array(
        "status" => "UNLOCKED", // Options: UNLOCKED, ARMED, LOCKED
        "goal_km" => 0,
        "current_km" => 0
    );
    file_put_contents($dataFile, json_encode($initialData));
}

// 2. READ CURRENT DATA
$data = json_decode(file_get_contents($dataFile), true);


// ====================================================================
// API SECTION (The ESP32 talks to this part)
// ====================================================================

if (isset($_GET['action'])) {
    header('Content-Type: application/json');

    // ESP32 asks: "What is the current status?"
    if ($_GET['action'] == 'get_status') {
        echo json_encode($data);
        exit();
    }

    // ESP32 says: "I have finished the countdown and locked the servo."
    if ($_GET['action'] == 'confirm_lock') {
        $data['status'] = 'LOCKED';
        file_put_contents($dataFile, json_encode($data));
        echo json_encode(["msg" => "Locked confirmed"]);
        exit();
    }

    // ESP32 says: "Here is the new distance from GPS."
    if ($_GET['action'] == 'update_distance' && isset($_GET['dist'])) {
        $data['current_km'] = floatval($_GET['dist']);
        
        // CHECK GOAL: If run is finished, unlock the bag!
        if ($data['current_km'] >= $data['goal_km'] && $data['status'] == 'LOCKED') {
            $data['status'] = 'UNLOCKED'; 
        }
        
        file_put_contents($dataFile, json_encode($data));
        echo json_encode(["msg" => "Distance updated", "new_status" => $data['status']]);
        exit();
    }
}


// ====================================================================
// UI SECTION (Your Phone Browser talks to this part)
// ====================================================================

// Handle Form Submit (When you click "Start Run")
if ($_SERVER['REQUEST_METHOD'] === 'POST' && isset($_POST['set_goal'])) {
    $data['goal_km'] = floatval($_POST['distance']);
    $data['status'] = 'ARMED'; // This tells ESP32 to start the 15s countdown
    $data['current_km'] = 0;
    file_put_contents($dataFile, json_encode($data));
    
    // Refresh page to show new status
    header("Refresh:0");
}

?>

<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Running Bag Control</title>
    <meta http-equiv="refresh" content="5">
    <style>
        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            background-color: #eef2f3;
            text-align: center;
            padding: 20px;
            margin: 0;
        }
        .container {
            max-width: 400px;
            margin: 0 auto;
            background: white;
            padding: 30px;
            border-radius: 20px;
            box-shadow: 0 10px 25px rgba(0,0,0,0.1);
        }
        h1 { color: #333; margin-bottom: 5px; }
        .status-box {
            padding: 15px;
            border-radius: 10px;
            margin: 20px 0;
            font-weight: bold;
            font-size: 1.2em;
            text-transform: uppercase;
        }
        .unlocked { background-color: #d4edda; color: #155724; border: 1px solid #c3e6cb; }
        .armed { background-color: #fff3cd; color: #856404; border: 1px solid #ffeeba; }
        .locked { background-color: #f8d7da; color: #721c24; border: 1px solid #f5c6cb; }
        
        input[type="number"] {
            width: 70%;
            padding: 15px;
            font-size: 1.2em;
            border: 2px solid #ddd;
            border-radius: 10px;
            text-align: center;
            margin-bottom: 15px;
        }
        button {
            background-color: #007bff;
            color: white;
            border: none;
            padding: 15px 30px;
            font-size: 1.2em;
            border-radius: 10px;
            cursor: pointer;
            width: 100%;
            transition: background 0.3s;
        }
        button:hover { background-color: #0056b3; }
        .progress {
            font-size: 3em;
            font-weight: bold;
            color: #007bff;
            margin: 10px 0;
        }
        p.small { color: #666; font-size: 0.9em; }
    </style>
</head>
<body>

    <div class="container">
        <h1>🏃 Running Bag</h1>
        <p>Team Destructors</p>

        <?php if ($data['status'] == 'UNLOCKED'): ?>
            <div class="status-box unlocked">🔓 BAG UNLOCKED</div>
            
            <p>Set a distance goal to lock the bag:</p>
            <form method="POST">
                <input type="number" step="0.01" name="distance" placeholder="0.5" required>
                <div style="margin-bottom: 10px; color: #888;">kilometers</div>
                <button type="submit" name="set_goal">START RUN</button>
            </form>
            <p class="small">⚠️ After clicking Start, you have <strong>15 seconds</strong> to put this phone inside the bag.</p>

        <?php elseif ($data['status'] == 'ARMED'): ?>
            <div class="status-box armed">⏳ ARMING...</div>
            <h3>HURRY!</h3>
            <p>Put the phone in the bag now.</p>
            <p>Locking in 15 seconds...</p>

        <?php elseif ($data['status'] == 'LOCKED'): ?>
            <div class="status-box locked">🔒 BAG LOCKED</div>
            
            <p>Keep running to unlock!</p>
            <div class="progress"><?php echo number_format($data['current_km'], 2); ?> km</div>
            <p>Goal: <?php echo number_format($data['goal_km'], 2); ?> km</p>
            
            <div style="width: 100%; background-color: #ddd; height: 20px; border-radius: 10px; margin-top: 20px;">
                <?php 
                    $percent = ($data['goal_km'] > 0) ? ($data['current_km'] / $data['goal_km']) * 100 : 0;
                    if($percent > 100) $percent = 100;
                ?>
                <div style="width: <?php echo $percent; ?>%; background-color: #28a745; height: 20px; border-radius: 10px;"></div>
            </div>
        <?php endif; ?>

    </div>

</body>
</html>