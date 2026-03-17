t <html><head><title>RTC Module</title>
t <script language=JavaScript type="text/javascript" src="xml_http.js"></script>
t <script language=JavaScript type="text/javascript">
# Define URL and refresh timeout
t var rtcUpdate = new periodicObj("rtc.cgx", 1000);
t function plotRTC() {
t   document.getElementById("display_time").innerHTML = document.getElementById("time_val").value;
t   document.getElementById("display_date").innerHTML = document.getElementById("date_val").value;
t }
t function periodicUpdateRtc() {
t   if(document.getElementById("rtcChkBox").checked == true) {
t     updateMultiple(rtcUpdate, plotRTC);
t     rtc_elTime = setTimeout(periodicUpdateRtc, rtcUpdate.period);
t   }
t   else
t     clearTimeout(rtc_elTime);
t }
t </script></head>
i pg_header.inc
t <h2 align="center"><br>RTC MODULE</h2>
t <form action=rtc.cgi method=post name=cgi>
t <input type=hidden value="rtc" name=pg>
t <table border=0 width=99%><font size="3">
t <tr bgcolor=#aaccff>
t  <th width=40%>Item</th>
t  <th width=60%>Value</th></tr>
# Here begin data setting
t <tr><td><img src=pabb.gif>Current Time</td>
c h 1 <td><span id="display_time">%s</span></td></tr>
t <tr><td><img src=pabb.gif>Current Date</td>
c h 2 <td><span id="display_date">%s</span></td></tr>
t <tr><td><img src=pabb.gif>Set Time (HH:MM:SS)</td>
t   <td><input type=text name=hours size=2 maxlength=2> :
t       <input type=text name=mins size=2 maxlength=2> :
t       <input type=text name=secs size=2 maxlength=2></td></tr>
t <tr><td><img src=pabb.gif>Set Date (MM-DD-YY)</td>
t   <td><input type=text name=month size=2 maxlength=2> -
t       <input type=text name=day size=2 maxlength=2> -
t       <input type=text name=year size=2 maxlength=2></td></tr>
t </font></table>
t <p align=center>
t <input type=submit name=set value="Send" id="sbm">
t <input type=reset value="Undo">
t <input type=checkbox id="rtcChkBox" onclick="periodicUpdateRtc()" checked>Periodic
t </p>
t <!-- Hidden fields for periodic update -->
t <input type="hidden" id="time_val" value="">
t <input type="hidden" id="date_val" value="">
t </form>
i pg_footer.inc
.