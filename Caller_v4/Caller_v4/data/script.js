var websocket;
var jsonString = "";
var positionCodePath = [];
var temp_singleModeChecked;
var temp_systemModeChecked;
var workingMode = 0;
var btn1ID = document.getElementById("btn1ID");
var btn2ID = document.getElementById("btn2ID");
var btn1IDnew;
var btn2IDnew;
var networkInforPack;
var onTab = 0;
var contentJson, sendStatus;
var time;

// Show the active content
function showContent(contentId) 
{
  var contents = document.querySelectorAll(".content");
  contents.forEach(function (content) {
    content.classList.remove("active");
  });
  document.getElementById(contentId).classList.add("active");
  toggleFormElements();
}

function buttonSelectChange() 
{
  var buttonName = document.getElementById("buttonSelect").value;
  console.log(buttonName);
  if (buttonName === "Button 1") 
  {
    var btn1Data = JSON.parse(networkInforPack.btn1ApiBody);
    document.getElementById("taskType").value = btn1Data.taskTyp;
    document.getElementById("jsonFormat").value = JSON.stringify(
      btn1Data,
      null,
      4
    );
    document.getElementById("apiUrl").value = networkInforPack.btn1Api;
  }
  if (buttonName === "Button 2") 
  {
    var btn2Data = JSON.parse(networkInforPack.btn2ApiBody);
    document.getElementById("taskType").value = btn2Data.taskTyp;
    document.getElementById("jsonFormat").value = JSON.stringify(
      btn2Data,
      null,
      4
    );
    document.getElementById("apiUrl").value = networkInforPack.btn2Api;
  }
}

// Switch to single mode
function switchToSingleMode() 
{
  if (workingMode) 
  {
    workingMode = 0;
    websocket.send("single");
    document.getElementById("singleModeContent").classList.add("active");
    document.getElementById("systemModeContent").classList.remove("active");
    toggleFormElements();
    document.getElementById("singleModeCheck").checked = false;
    document.getElementById("systemModeCheck").checked = false;
  }
}

// Switch to system mode
function switchToSystemMode() 
{
  if (workingMode == 0) 
  {
    workingMode = 1;
    websocket.send("system");
    document.getElementById("singleModeContent").classList.remove("active");
    document.getElementById("systemModeContent").classList.add("active");
    toggleFormElements();
    document.getElementById("singleModeCheck").checked = false;
    document.getElementById("systemModeCheck").checked = false;
  }
}

// Validate password
function validatePassword() 
{
  var wifipassword = document.getElementById("wifipassword").value;
  var confirmpassword = document.getElementById("confirmpassword").value;
  if (wifipassword != confirmpassword) 
  {
    alert("Passwords do not match!");
    return false;
  }
  return true;
}

// WebSocket connection open
function onOpen() 
{
  websocket.send("getBoardInfor");
}

// WebSocket connection close
function onClose(event) 
{
  // console.log("Connection died: " + event);
  onTab = 0;
}

function getNetwork() 
{
  websocket.send("getNetwork");
  onTab = 1;
}

function getIOStatus() 
{
  websocket.send("getIO");
  onTab = 2;
}

function functionSetup() 
{
  // console.log("get function");
  websocket.send("getFunction");
  onTab = 3;
  if (workingMode) {
    document.getElementById("singleModeContent").classList.remove("active");
    document.getElementById("systemModeContent").classList.add("active");
  } else {
    document.getElementById("singleModeContent").classList.add("active");
    document.getElementById("systemModeContent").classList.remove("active");
    buttonSelectChange();
  }
}

// WebSocket message received
function onMessage(event) 
{
  networkInforPack = JSON.parse(event.data);
  // console.log(networkInforPack);
  workingMode = networkInforPack.workingMode;
  document.getElementById("apwifiName").innerHTML = networkInforPack.apwifiName;
  document.getElementById("apIpAddr").innerHTML = networkInforPack.apIpAddr;
  document.getElementById("apMacAddr").innerHTML = networkInforPack.apMacAddr;
  document.getElementById("staWifiName").innerHTML = networkInforPack.staWifiName;
  document.getElementById("staSignalStrength").innerHTML = networkInforPack.staSignalStrength;
  document.getElementById("staIpAddr").innerHTML = networkInforPack.staIpAddr;
  document.getElementById("staMacAddr").innerHTML = networkInforPack.staMacAddr;
  document.getElementById("btn1ID").value = networkInforPack.btn1ID;
  document.getElementById("btn2ID").value = networkInforPack.btn2ID;
  document.getElementById("btn1Enable").checked = networkInforPack.btn1Enable;
  document.getElementById("btn2Enable").checked = networkInforPack.btn2Enable;
  document.getElementById("singleModeCheck").checked = networkInforPack.singleMode;
  document.getElementById("systemModeCheck").checked = networkInforPack.systemMode;
  document.getElementById("callerName").value = networkInforPack.callerName;
  document.getElementById("ipBroker").value = networkInforPack.ipSystemMode;
  btn1Mode = networkInforPack.btn1Mode;
  btn2Mode = networkInforPack.btn2Mode;
  contentJson = networkInforPack.bodyJson;
  sendStatus = networkInforPack.statusJson;

  singleMode = networkInforPack.singleMode;
  systemMode = networkInforPack.systemMode;

  if (networkInforPack.btn1State === true) 
  {
    btn1State.classList.add("on");
    btn1State.classList.remove("off");
  } 
  else 
  {
    btn1State.classList.add("off");
    btn1State.classList.remove("on");
  }
  if (networkInforPack.btn2State === true) 
  {
    btn2State.classList.add("on");
    btn2State.classList.remove("off");
  } 
  else 
  {
    btn2State.classList.add("off");
    btn2State.classList.remove("on");
  }

  if (btn1Mode === "1") 
  {
    document.getElementById("pickupCheck1").checked = true;
    document.getElementById("confirmCheck1").checked = false;
  } 
  else if (btn1Mode === "2") 
  {
    document.getElementById("pickupCheck1").checked = false;
    document.getElementById("confirmCheck1").checked = true;
  }

  if (btn2Mode === "1") 
  {
    document.getElementById("pickupCheck2").checked = true;
    document.getElementById("confirmCheck2").checked = false;
  } 
  else if (btn2Mode === "2") 
  {
    document.getElementById("pickupCheck2").checked = false;
    document.getElementById("confirmCheck2").checked = true;
  }

  if ((contentJson != "None") && (sendStatus != "None")) 
  {
    addConsoleLog(`Time: ${time} - ${contentJson} - ${sendStatus}`);
    contentJson = "None";
    sendStatus = "None";
  }
}

function saveButton(event) 
{
  const saveButton = event.target;
  const buttonContainer = saveButton.closest(".btnInfor");
  const label = buttonContainer.querySelector("label").innerText;
  if (label === "Button 1") 
  {
    btn1IDnew = document.getElementById("btn1ID").value;
    if (btn1IDnew !== "") 
    {
      if (btn1ID !== btn1IDnew) 
      {
        btn1ID = btn1IDnew;
        websocket.send(label + ":" + btn1ID);
        alert("Save button ID");
      }
    }
  } 
  else if (label === "Button 2") 
  {
    btn2IDnew = document.getElementById("btn2ID").value;
    if (btn2IDnew !== "") 
    {
      if (btn2ID !== btn2IDnew) 
      {
        btn2ID = btn2IDnew;
        websocket.send(label + ":" + btn2ID);
        alert("Save button ID");
      }
    }
  }
}

function saveNameCaller() {
  var nameCaller = document.getElementById("callerName").value;
  websocket.send("callerName:" + nameCaller);
  alert("Save Name Caller");
}

function updateButtonState(buttonNumber) {
  if (buttonNumber === 1) {
    const pickupChecked = document.getElementById("pickupCheck1").checked;
    const confirmChecked = document.getElementById("confirmCheck1").checked;

    if (pickupChecked && confirmChecked) {
      // If both are checked, uncheck the confirm checkbox
      document.getElementById("confirmCheck1").checked = false;
    }
  } else if (buttonNumber === 2) {
    const pickupChecked = document.getElementById("pickupCheck2").checked;
    const confirmChecked = document.getElementById("confirmCheck2").checked;

    if (pickupChecked && confirmChecked) {
      // If both are checked, uncheck the confirm checkbox
      document.getElementById("confirmCheck2").checked = false;
    }
  }
}

function saveSystemMode() {
  var btn1pickup = document.getElementById("pickupCheck1").checked;
  var btn1confirm = document.getElementById("confirmCheck1").checked;
  var btn2pickup = document.getElementById("pickupCheck2").checked;
  var btn2confirm = document.getElementById("confirmCheck2").checked;
  var ipBroker = document.getElementById("ipBroker").value;

  websocket.send("ipSystemMode:" + ipBroker);

  if (btn1pickup) {
    websocket.send("btn1pickup");
    //console.log("btn 1 pickup");
  } else if (btn1confirm) {
    websocket.send("btn1confirm");
    //console.log("btn 1 confirm");
  }

  if (btn2pickup) 
  {
    websocket.send("btn2pickup");
    //console.log("btn 2 pickup");
  } 
  else if (btn2confirm) 
  {
    websocket.send("btn2confirm");
    //console.log("btn 2 confirm");
  }

  alert("Save System Mode");
}

function btnEnableforTask(event) {
 const saveButton = event.target;
  const buttonContainer = saveButton.closest(".btnInfor");
  const label = buttonContainer.querySelector("label").innerText;

  if (label === "Button 1") 
  {
    if (document.getElementById("btn1Enable").checked) 
    {
      websocket.send("btn1Enable");
      console.log("btn 1 enable");
    } 
    else 
    {
      websocket.send("btn1Disable");
      console.log("btn 1 disable");
    }
  } 
  else if (label === "Button 2") 
  {
    if (document.getElementById("btn2Enable").checked) 
    {
      websocket.send("btn2Enable");
      console.log("btn 2 enable");
    } 
    else 
    {
      websocket.send("btn2Disable");
      console.log("btn 2 disable");
    }
  }
}

// Load WebSocket connection
function load() {
  websocket = new WebSocket("ws://" + window.location.hostname + ":80/ws");
  websocket.onopen = onOpen;
  websocket.onclose = onClose;
  websocket.onmessage = onMessage;
}

window.addEventListener("load", load);

function jsonChange() 
{
  var taskType = document.getElementById("taskType").value;
  var buttonName = document.getElementById("buttonSelect").value;
  var req = buttonName.replace(/ /g, "");
  const positionFields = document.querySelectorAll(".position-field");

  positionCodePath = [];

  positionFields.forEach((positionField, index) => {
    const positionCode = positionField.querySelector(
      'input[name^="position"]'
    ).value;
    const type = positionField.querySelector('input[name^="type"]').value;
    positionCodePath.push({ positionCode, type });
  });

  const jsonObject = {
    reqCode: req,
    taskTyp: taskType,
    positionCodePath,
  };

  jsonString = JSON.stringify(jsonObject, null, 2);
  document.getElementById("jsonFormat").value = jsonString;
}

function saveJson() 
{
  var apiUrl = document.getElementById("apiUrl").value;
  var buttonSelect = document.getElementById("buttonSelect").value;
  if (workingMode == 0) 
  {
    if (jsonString && apiUrl) 
    {
      var taskType = document.getElementById("taskType").value;
      var buttonJsonBody = {
        reqCode: "",
        taskTyp: taskType,
        positionCodePath: positionCodePath,
      };
      var jsonObject = {
        apiUrl: apiUrl,
        button: buttonSelect,
        body: buttonJsonBody,
      };
      jsonObject = `${JSON.stringify(jsonObject)}`;
      console.log(jsonObject);
      websocket.send(jsonObject);
      alert("Saved JSON for " + buttonSelect);
    } 
    else {
      alert("No JSON generated or API URL is empty");
    }
  }
}

let positionCount = 0;

function addPositionField() 
{
  positionCount++;

  // Create elements for Position input
  const positionDiv = document.createElement("div");
  positionDiv.classList.add("position-field");

  const positionLabel = document.createElement("label");
  positionLabel.textContent = `P${positionCount}:`;

  const positionInput = document.createElement("input");
  positionInput.type = "text";
  positionInput.name = `position${positionCount}`;
  positionInput.placeholder = "Enter Position";
  positionInput.required = true;

  positionDiv.appendChild(positionLabel);
  positionDiv.appendChild(positionInput);

  // Create elements for Type input
  const typeLabel = document.createElement("label");
  typeLabel.textContent = `Type${positionCount}:`;

  const typeInput = document.createElement("input");
  typeInput.type = "text";
  typeInput.name = `type${positionCount}`;
  typeInput.placeholder = "Enter Type";
  typeInput.required = true;

  positionDiv.appendChild(typeLabel);
  positionDiv.appendChild(typeInput);

  // Append the new fields to the form
  const positionFieldsContainer = document.getElementById(
    "position-fields-container"
  );
  positionFieldsContainer.appendChild(positionDiv);

  typeInput.oninput = jsonChange;
  positionInput.oninput = jsonChange;
}

function removePositionField() 
{
  const positionFieldsContainer = document.getElementById(
    "position-fields-container"
  );

  // Remove last added Position and Type fields
  const positionFields =
    positionFieldsContainer.getElementsByClassName("position-field");
  if (positionFields.length > 0) {
    positionFieldsContainer.removeChild(
      positionFields[positionFields.length - 1]
    );
    positionCount--;
  }
}

function contentLoadedDOM() 
{
  toggleFormElements();
}

document.addEventListener("DOMContentLoaded", contentLoadedDOM);

function toggleFormElements() 
{
  const singleModeChecked = document.getElementById("singleModeCheck").checked;
  const systemModeChecked = document.getElementById("systemModeCheck").checked;
  const singleModeContent = document.getElementById("singleModeContent");
  const systemModeContent = document.getElementById("systemModeContent");

  // Toggle form elements based on checkbox states
  if (singleModeChecked) 
  {
    toggleElements(singleModeContent, true);
    toggleElements(systemModeContent, false);
  }
  else if (systemModeChecked) 
  {
    toggleElements(systemModeContent, true);
    toggleElements(singleModeContent, false);
  } 
  else {
    toggleElements(singleModeContent, false);
    toggleElements(systemModeContent, false);
  }
}

function toggleElements(container, isEnabled) 
{
  const elements = container.querySelectorAll(
    "input, button, textarea, select"
  );
  elements.forEach((element) => {
    if (element.type !== "checkbox" && element.type !== "radio") 
    {
      element.disabled = !isEnabled;
    }
  });
  if(container.id === "systemModeContent") {
    document.getElementById('pickupCheck1').disabled = !isEnabled;
    document.getElementById('confirmCheck1').disabled = !isEnabled;
    document.getElementById('pickupCheck2').disabled = !isEnabled;
    document.getElementById('confirmCheck2').disabled = !isEnabled;
  }
}

function updateTime() 
{
  const timeDisplay = document.getElementById('time-display');
  const now = new Date();
  const formattedTime = now.toLocaleTimeString();
  timeDisplay.textContent = formattedTime;
  time = formattedTime
}

setInterval(updateTime, 1000); // Update time every second
updateTime(); // Initial call to display the time immediately

function addConsoleLog(message) 
{
  const consoleLog = document.getElementById("consoleLog");
  const logEntry = document.createElement("div");
  logEntry.textContent = message;
  consoleLog.appendChild(logEntry);

  // Scroll to the bottom of the console log to show the latest message
  consoleLog.scrollTop = consoleLog.scrollHeight;
}