# Video Demonstration
[Light Room](https://drive.google.com/file/d/10H3eVBLkLobF5fKExg5yxhuzT5igl3rj/view?usp=drive_link)
[Dark Room](https://drive.google.com/file/d/10H3eVBLkLobF5fKExg5yxhuzT5igl3rj/view?usp=drive_link)

# Startup Sequence
1. Turret calibrates its 2 photoresistors reading to agree on equal amount of incoming light
2. Turrets rotates through full range and measures ambient light for each sensor
3. Enters Manual Mode

# Manual Mode
Joy stick controls rotation\
Clicking the joystick attempts to enter tracking mode if no target is found stays in manual

# Tracking Mode
Tracks light target by rotating based on sensors light received difference\
Exit tracking by clicking the joystick

# How It Works
Startup light measurement stores ambient light for each angle\
Light received is compared to ambient light (depending on rotation) to give an light score for each sensor\
To begin track, light sensors must be receiving a significant light score (sensor reports light above ambient + margin)\
In tracking the turrets rotates in the direction of the sensor with the higher light score

# Future
Fun project created in a couple hours, plan to add dynamic ambient light data updating and potentially combining with other project such as a mobile hull
\
\
![layout](IMG_4762.png)
