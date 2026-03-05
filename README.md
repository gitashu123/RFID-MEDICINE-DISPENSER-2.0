# RFID-BASED-AUTOMATIC-MEDICINE-DISPENSER
Automatic RFID-Based Smart Medicine Dispenser
1. Project Overview
The Automatic Smart Medicine Dispenser is an ESP32-based device designed to automatically dispense medicines to patients at the correct scheduled time. The system is connected to a mobile application where a doctor or nurse can enter the patient's medicine schedule and dosage.
At the scheduled time, the device alerts the patient using a buzzer. The patient must verify their identity using an RFID card. After successful verification, the machine automatically dispenses the required number of tablets.
This system helps reduce medicine timing errors, overdoses, and missed doses, especially for elderly patients or hospitals.
2. Main Components Used
The system uses the following hardware components:
ESP32 Microcontroller – Main controller of the system
RFID Module (MFRC522) – Patient identification and verification
RTC Module (DS3231) – Maintains accurate time for medicine schedule
Servo Motors (3 units) – Used for rotating disks and dispensing medicines
Ultrasonic Sensor – Detects whether medicine has been dispensed
Buzzer – Alerts the patient when it is medicine time
PVC Pipe Structure – Mechanical support for rotating disks
Rotating and Fixed Disks – Store and dispense medicines
3. Mechanical Design of the Dispenser
The dispenser uses a multi-disk gravity-based dispensing mechanism.
Disk Structure
The system contains five disks:
Top Fixed Disk
Top Rotating Disk (3 medicine compartments)
Middle Fixed Disk (single hole for controlled drop)
Bottom Rotating Disk (6 collection points)
Bottom Slanted Output Disk
The disks are connected using PVC pipes and servo motors.
4. Working Mechanism
Step 1 – Medicine Storage
The top rotating disk contains three medicine compartments:
Compartment A
Compartment B
Compartment C
Each compartment stores a different type of medicine.
Small holes at the bottom of the compartments allow tablets to fall when aligned.
Step 2 – Medicine Selection
The Top Servo Motor (Servo 1) rotates the top disk to align the selected compartment with the hole in the middle fixed disk.
This determines which medicine will be dispensed.
Step 3 – Dose Control
The Bottom Servo Motor (Servo 2) rotates the bottom disk which has six collection points.
Each position collects one tablet.
If the prescription requires:
2 tablets → servo rotates to two positions
3 tablets → servo rotates to three positions
This ensures accurate dosage control.
Step 4 – Medicine Collection
When the top and middle holes align:
A tablet falls from the selected compartment.
It lands in the current collection point on the bottom rotating disk.
The process repeats until the required number of tablets is collected.
Step 5 – Medicine Detection
An Ultrasonic Sensor checks whether tablets have successfully dropped into the collection area.
This prevents dispensing errors.
(Future improvement: IR break beam sensor for better accuracy.)
Step 6 – Medicine Output
A third servo (Servo 3) with an L-shaped arm pushes all collected tablets from the bottom disk.
The tablets then fall onto a slanted output disk, allowing them to slide outside the machine for the patient.
5. Patient Verification System
When it is time for medicine:
The RTC module checks the scheduled time.
The buzzer starts beeping to alert the patient.
The patient scans their RFID card.
If the RFID is valid:
The buzzer stops
The medicine dispensing process begins.
This ensures that only the correct patient receives the medicine.
6. Mobile Application Integration
A mobile application is used by doctors or nurses to:
Enter patient information
Set medicine schedules
Select medicine type (A, B, or C)
Define the number of tablets required
The ESP32 connects to the app through WiFi and updates the schedule automatically.
7. System Advantages
The system provides several benefits:
Reduces missed medicines
Prevents incorrect dosage
Improves patient safety
Useful for elderly patients
Useful for hospitals and home care
Automated and easy to operate
8. Future Improvements
The system can be further enhanced by adding:
Mobile notifications
LCD display
Weight sensor to confirm tablet count
Cloud database
Battery backup
Medicine level detection.
