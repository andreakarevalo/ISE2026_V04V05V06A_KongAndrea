t <html><head><title>RTC Module</title>
t <style>
t   body { background-color: white; color: black; font-family: Arial, sans-serif; }
t   h2 { color: #333; text-align: center; font-size: 28px; }
t   .display-box { 
t     background-color: #e6f0ff; 
t     border: 2px solid #0066cc; 
t     border-radius: 10px; 
t     padding: 20px; 
t     margin: 20px auto; 
t     width: 80%;
t     text-align: center;
t     box-shadow: 2px 2px 10px #ccc;
t   }
t   .time-display { 
t     font-size: 48px; 
t     font-weight: bold; 
t     letter-spacing: 5px;
t     color: #0066cc;
t   }
t   .date-display { 
t     font-size: 32px; 
t     margin-top: 10px;
t     color: #0066cc;
t   }
t   .config-panel {
t     background-color: #f0f0f0;
t     border: 1px solid #0066cc;
t     border-radius: 8px;
t     padding: 15px;
t     margin: 20px auto;
t     width: 70%;
t   }
t   .slider-container {
t     display: flex;
t     align-items: center;
t     justify-content: center;
t     margin: 20px 0;
t   }
t   .slider {
t     -webkit-appearance: none;
t     width: 60px;
t     height: 30px;
t     background: #ccc;
t     border-radius: 15px;
t     border: 2px solid #0066cc;
t     outline: none;
t     position: relative;
t     cursor: pointer;
t   }
t   .slider:before {
t     content: '';
t     position: absolute;
t     width: 26px;
t     height: 26px;
t     border-radius: 13px;
t     background: #0066cc;
t     top: 0px;
t     left: 0px;
t     transition: 0.3s;
t   }
t   .slider:checked:before {
t     left: 30px;
t     background: #0066cc;
t   }
t   .slider-label {
t     margin: 0 10px;
t     font-size: 16px;
t   }
t   input[type=text] {
t     background-color: white;
t     border: 1px solid #0066cc;
t     padding: 5px;
t     margin: 2px;
t     text-align: center;
t   }
t   input[type=submit], input[type=reset] {
t     background-color: #0066cc;
t     border: none;
t     color: white;
t     padding: 8px 20px;
t     margin: 5px;
t     cursor: pointer;
t     font-weight: bold;
t     border-radius: 4px;
t   }
t   input[type=submit]:hover {
t     background-color: #004999;
t   }
t   input[type=reset] {
t     background-color: #666;
t   }
t   input[type=reset]:hover {
t     background-color: #444;
t   }
t </style>
t <script language=JavaScript type="text/javascript" src="xml_http.js"></script>
t <script language=JavaScript type="text/javascript">
t var rtcUpdate = new periodicObj("rtc.cgx", 1000);
t function plotRTC() {
t   document.getElementById("display_time").innerHTML = document.getElementById("time_val").value;
t   document.getElementById("display_date").innerHTML = document.getElementById("date_val").value;
t }
t function togglePeriodic() {
t   if(document.getElementById("periodicSlider").checked == true) {
t     updateMultiple(rtcUpdate, plotRTC);
t     rtc_elTime = setTimeout(togglePeriodic, rtcUpdate.period);
t   }
t   else
t     clearTimeout(rtc_elTime);
t }
t </script></head>
i pg_header.inc
t <h2 align="center">RTC MODULE</h2>
t 
t <div class="display-box">
t   <div class="time-display" id="display_time"><!--#cgi h1="%s"--></div>
t   <div class="date-display" id="display_date"><!--#cgi h2="%s"--></div>
t </div>
t 
t <form action=rtc.cgi method=post name=cgi>
t <input type=hidden value="rtc" name=pg>
t 
t <div class="config-panel">
t   <h3 style="text-align:center;">Set Time</h3>
t   <div style="text-align:center;">
t     <input type=text name=hours size=2 maxlength=2 placeholder="HH"> :
t     <input type=text name=mins size=2 maxlength=2 placeholder="MM"> :
t     <input type=text name=secs size=2 maxlength=2 placeholder="SS">
t   </div>
t   
t   <h3 style="text-align:center; margin-top:20px;">Set Date</h3>
t   <div style="text-align:center;">
t     <input type=text name=month size=2 maxlength=2 placeholder="MM"> -
t     <input type=text name=day size=2 maxlength=2 placeholder="DD"> -
t     <input type=text name=year size=2 maxlength=2 placeholder="YY">
t   </div>
t </div>
t 
t <div class="slider-container">
t   <span class="slider-label">Manual</span>
t   <input type="checkbox" id="periodicSlider" class="slider" onclick="togglePeriodic()">
t   <span class="slider-label">Periodic</span>
t </div>
t 
t <div style="text-align:center; margin:20px;">
t   <input type=submit name=set value="Update RTC">
t   <input type=reset value="Reset">
t </div>
t 
t <!-- Hidden fields for periodic update -->
t <input type="hidden" id="time_val" value="">
t <input type="hidden" id="date_val" value="">
t </form>
i pg_footer.inc
.