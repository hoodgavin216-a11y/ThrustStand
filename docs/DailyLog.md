11/18/2026 
Setup GitHub and began organizing parts list. 
Started initial designs and contacted Gifted and Talented coordinator to apply for grant (to afford materials). 

11/19/2026
Collected donations from friends and teachers--like an UNO R3 micro controller--to cover as much of the project as possible. 
Began collecting resources to learn key concepts such as voltage & amp draw of motor and RMP laws. 
First learned what a loadcell is, and found a cheap version from https://shillehtek.com/
Learned that the specific load cell gives an analogue signal (~5-10 mV) at full load, but Arduino can only provide 1-2 steps across 5kg range for analogue pins. 
Either have to use another more advanced micro-controller, or amplify and convert load cell signal. 
Choose ESP32 as new micro controller as a result. 
Currently 11:30 pm, finishing part list; ran into some small issues with back orders and voltage incompatibility. 

11/20/2026
Began creating paper drawings for CAD reference. 
Checking the availably of my libraries local 3d printer for the several 3d printed parts. 
Creating 1st base plate for printing, workshopping measurements.
Modeled some of the key components for easy conjunction in fusion assembly. 

11/21/2026
Uploaded several CAD designs to Github.
Still no updates on components order or grant. 
Counting work on final design.

11/22/2026
Learning what ESP32 drivers are and how SCL vs SDA work to send and receive data.
Programming demo version for ESP32 and MPU sensor in Wokwi.

11/23/2026
Programmed demo version for both MPU sensor and LoadCell in Wokwi.

11/24/2026
Researched specifications for motor, loadcell, and MPU sensor.
Designed and fabricated Motor/Sensor head plate at local makerspace.

11/25/2026
Learned what matplotlib is, and how to use it for the project.

11/26/2026
Learned and practiced with Google Colab, an open source platform for data analysis, not dissimilar to matplotlib.
Learned how to utilize pandas with python.

11/27/2026
Spent the day analyzing sample data from a real world MPU, focuses on acceleration.
Analyzed acceleration as a combined xyz scalar.
Used Peak-to-Peak, Crest Factor, Rolling Average, and Frequency Residuals to find anomolies and colleration within the data.
Finally created a program to complete a Fast Fourier Transform and find max amplitude corresponding frequency. 

11/28/2026
Began work on a python function to complete a FFT on any necessary parameters, combining the principles for 11/27/2026.
This will combine all key python principles for easily ultization once parts arrive and I'm able to create the physicial thrust stand and derive real values. 

11/29/2026
Finalizing the FFT Skeleton Function.
Adding a Returned Dictionary, Plotting, and an exportable Spectrum Table.

11/30/2026
Completed some additional research on FFT.
I realized that the current program doesn't use a Hanning window.
Also realized that my current magnitude of a 3D vector equation ignores all negative acceleration values.
Reworked my FFT Skeleton to accommodate these factors.
Ran test on FFT Skeleton using a public repository containing acceleration values and corresponding FFT analysis.
My values where within a ~0.0001 Hz margin of error of the repositories. 

12/1/2026
Researching Momentum Theory to calculate motor efficiency.
Learning basic concepts like Bernoulli's Principles and Mass Flow Rate.

12/2/2026
Finalized notes on momentum theory.
Hand derived V_p equation using notes.

12/3/2026
Beginning work on python script to calculate motor efficiency with P/P.
Using single functions to calculate air density and propeller area according to my notes. 

12/4/2026
Received propeller, current sensor, and dc motor.
Built 1st first of skeleton momentum theory colab script.

12/5/2026
Printed first version of motor and sensor head.
Uploaded V1 MT script to main branch.
Beginning work on V2 of motor and sensor head as V1 wasn't sucessful.

12/6/2026
Researched to find errors and inaccuracies in my MT script. 
Also working on key limitations of the script (such as v_0 = 0, or flat disk inaccuracies) for the later write up.

12/7/2026
Fixed key inaccuracies within the script: eliminating NaNs and 0s in sensor readings, adding log graph, and re-creating density function. 

12/8/2026
Refined momentum theory script to get it ready for data. 

12/9/2026
Refined vibration (FFT) script to get it ready for data. 

12/10/2026
Received the rest of the parts from GT grant.
Reordered ESP32 as part was missing.

12/11/2026
Set up esp32 connection and began wiring.
Set up breadboard with MPU, Load Cell, and IR sensor. 

12/12/2026
Esp32 seems to have an electrical failure. 
Spent a few hours debugging with a milimeter, almost garrenteeed failure in the RX and TX shield. 

12/13/2026
Ordered a Arduino r4 as a replacement to the esp32.

12/14/2026
Creating new design for head plate.
Loading CAD models for MPU6050, kg Load Cell, and TCRT5000. 
Organizing to print at local maker space.

12/15/2026
Fabicated new design of head plate at markerspace.
Learned how to solder for future use on MPU and Load Cell.

12/16/2026
Researched electrical requirements for the sensors.
Began wiring breadboard, R4, Current sensor, and photo sensor.

12/17/2026
Wrote test code for aurdino R4 to confirm functionallity.
Wrote test code for Current Sensor.

12/18/2026
Designed support stand to hold Load cell--connected to head plate.
Soldered MPU sensor.
Wired MPU sensor to R4.
Wrote test code for MPU sensor.

12/19/2026
Printed support stand at local markerspace.
Soldered HX711 input and output pin.
Wrote test code for Photo sensor.

12/20/2026
Performed tests on the photo, mpu, and current sensors
Wired load cell to R4.
Finished Colab Script for Momentum Analysis.

12/21/2026
Created block diagram for wiring.
Started work on write-up section.

12/22/2026
Bought 3M bolts for assembly.
Updated ReadMe and overaching github orgnization.
Assembled Thrust Stand. 
Wrote script for testing load cell.
Wrote script for testing Motor.
Ran tests on motor and load cell.

12/23/2026
Connected Current sensor using higher gauge wire.
Tared Loadcell and found calibration number.
Wrote final sketch for the thruststand.
Updated final sketch because of error in RPM/IR sensor readings.
Ran safety tests without prop.
Ran Tests 1 and 2 of throttle at 20 through 50 percent.

12/24/2026
Found another error in RMP readings.
Fixed sensor, ran tests 1-4 at 20, 30,40, and 50 percent throttle at ten sec intervals.
Found small non-motor vibration in stand (would ruin FFT)
Fixed vibration.
Ran Vibration tests 1-5 at 0, 20, 30, 40, and 50 percent throttle.
Transferred data from serial monitor to VS Code.
Cleaned Data.
Changed plain text files to CSVs for FFT and momentum analysis. 

12/25/2026
Completed analysis for vibration.
Completed analysis for momentum.
Updated both scripts to generate representative images.
Exported images and summary CSVs for momentum and vibration.
Updated parts list.
Updated readme.

12/26/2026
Updated readme.

12/27/2026
Updated analysis overview.
Updated cad overview.
Updated data overview.
Updated docs overview.
Updated firmware overview.
Updated hardware overview.

12/28/2026
Project is finished!
