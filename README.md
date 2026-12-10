# Startup Sequence
1. Turret calibrates its 2 photoresistors reading to agree on equal amount of incoming light
2. Turrets rotates through full range and measures ambient light for each sensor
3. Enters Manual Mode

# Manual Mode
Joy stick controls rotation
Clicking the joystick attempts to enter tracking mode if no target is found stays in manual

# Tracking Mode
Tracks light target by rotating based on sensors light received difference
Exit tracking by clicking the joystick

# How It Works
Light received is compared to ambient light to give an light score for each sensor
To begin track, light sensors must be receiving a significant light score (sensor reports light above ambient + margin)
In tracking the turrets rotates in the direction of the sensor with the higher light score
