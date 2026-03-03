var websocket;
var generatedJson = '';
var count1 = 0;
var count2 = 0;
var reqCode = '';
var reqCode1 = '';
var reqCode2 = '';
var taskType1 = '';
var taskType2 = '';
var positionCodePath = [];
var positionCodePath1 = [];
var positionCodePath2 = [];
var temp_singleModeChecked;
var temp_systemModeChecked;
var temp_singleModeChecked2;
var temp_systemModeChecked2;

// Show the active content
function showContent(contentId) {
  var contents = document.querySelectorAll(".content");
  contents.forEach(function (content) {
    content.classList.remove("active");
  });
  document.getElementById(contentId).classList.add("active");
  toggleFormElements();
}

// Switch to single mode
function switchToSingleMode() {
  document.getElementById('singleModeContent').classList.add('active');
  document.getElementById('systemModeContent').classList.remove('active');
  toggleFormElements();
}

// Switch to system mode
function switchToSystemMode() {
  document.getElementById('singleModeContent').classList.remove('active');
  document.getElementById('systemModeContent').classList.add('active');
  toggleFormElements();
}

// Validate password
function validatePassword() {
  var wifipassword = document.getElementById("wifipassword").value;
  var confirmpassword = document.getElementById("confirmpassword").value;
  if (wifipassword != confirmpassword) {
    alert("Passwords do not match!");
    return false;
  }
  return true;
}

// WebSocket connection open
function onOpen(event) {
  websocket.send("getBoardInfor");
}

// WebSocket connection close
function onClose(event) {
  console.log("Connection died: " + event);
}

// WebSocket message received
function onMessage(event) {
  var networkInforPack = JSON.parse(event.data);
  document.getElementById("apwifiName").innerHTML = networkInforPack.apwifiName;
  document.getElementById("apIpAddr").innerHTML = networkInforPack.apIpAddr;
  document.getElementById("apMacAddr").innerHTML = networkInforPack.apMacAddr;
  document.getElementById("staWifiName").innerHTML = networkInforPack.staWifiName;
  document.getElementById("staSignalStrength").innerHTML = networkInforPack.staSignalStrength;
  document.getElementById("staIpAddr").innerHTML = networkInforPack.staIpAddr;
  document.getElementById("staMacAddr").innerHTML = networkInforPack.staMacAddr;
  document.getElementById("btn1Name").value = networkInforPack.btn1Name;
  document.getElementById("btn2Name").value = networkInforPack.btn2Name;
  document.getElementById("apiURL").value = networkInforPack.apiURL;
  document.getElementById("device-name").value = networkInforPack.deviceName;

  if (networkInforPack.btn1State == "1") {
    btn1State.textContent = " ";
    btn1State.classList.add('on');
    btn1State.classList.remove('off');
  } else if (networkInforPack.btn1State == "0") {
    btn1State.textContent = " ";
    btn1State.classList.add('off');
    btn1State.classList.remove('on');
  }

  if (networkInforPack.btn2State == "1") {
    btn2State.textContent = " ";
    btn2State.classList.add('on');
    btn2State.classList.remove('off');
  } else if (networkInforPack.btn2State == "0") {
    btn2State.textContent = " ";
    btn2State.classList.add('off');
    btn2State.classList.remove('on');
  }

  if (networkInforPack.activecheckbtn1 == "1") {
    document.getElementById("activecheckbtn1").checked = true;
  }
  else if (networkInforPack.activecheckbtn1 == "0") {
    document.getElementById("activecheckbtn1").checked = false;
  }
  
  if (networkInforPack.activecheckbtn2 == "1") {
    document.getElementById("activecheckbtn2").checked = true;
  }
  else if (networkInforPack.activecheckbtn2 == "0") {
    document.getElementById("activecheckbtn2").checked = false;
  }

  if (networkInforPack.singleModeCheck == "1") {
    temp_singleModeChecked2 = true;
    document.getElementById("singleModeCheck").checked = true;
    document.getElementById("systemModeCheck").checked = false;
  }
  else if (networkInforPack.systemModeCheck == "1") {
    temp_systemModeChecked2 = true;
    document.getElementById("systemModeCheck").checked = true;
    document.getElementById("singleModeCheck").checked = false;
  }


}

function saveButton1Name() {
  const inputButton1NameField = document.getElementById('btn1Name');
  websocket.send(`Button 1:${inputButton1NameField.value}`);
}

function saveButton2Name() {
  const inputButton2NameField = document.getElementById('btn2Name');
  websocket.send(`Button 2:${inputButton2NameField.value}`);
}

function ButtonNameEdit() {
  toggleButtonNameEdit('activecheckbtn1', 'btn1Name');
  toggleButtonNameEdit('activecheckbtn2', 'btn2Name');
  if (document.getElementById('activecheckbtn1').checked) {
    websocket.send("checkbtn1");
  }
  else if (!document.getElementById('activecheckbtn1').checked) {
    websocket.send("uncheckbtn1");
  }

  if (document.getElementById('activecheckbtn2').checked) {
    websocket.send("checkbtn2");
  }
  else if (!document.getElementById('activecheckbtn2').checked) {
    websocket.send("uncheckbtn2");
  }
}

function toggleButtonNameEdit(checkBoxId, buttonNameId) {
  const checkBox = document.getElementById(checkBoxId);
  const inputField = document.getElementById(buttonNameId);
  inputField.disabled = !checkBox.checked;
}

// Load WebSocket connection
function load() {
  websocket = new WebSocket("ws://" + window.location.hostname + ":80/ws");
  websocket.onopen = onOpen;
  websocket.onclose = onClose;
  websocket.onmessage = onMessage;
}

function sendAPIRequest(data) {
  fetch(document.getElementById('apiURL').value, {
    method: 'POST',
    headers: {
      'Content-Type': 'application/json',
    },
    body: data,
  })
  .then(response => response.json())
  .then(data => {
    console.log('API Response:', data);
  })
  .catch(error => {
    console.error('Error sending API request:', error);
  });
}

window.addEventListener("load", load);

document.addEventListener('DOMContentLoaded', () => {

  let positionCount = 0;

  function addPositionField() {
    positionCount++;

    // Create elements for Position input
    const positionDiv = document.createElement('div');
    positionDiv.classList.add('position-field');

    const positionLabel = document.createElement('label');
    positionLabel.textContent = `P${positionCount}:`;

    const positionInput = document.createElement('input');
    positionInput.type = 'text';
    positionInput.name = `position${positionCount}`;
    positionInput.placeholder = 'Enter Position';
    positionInput.required = true;

    positionDiv.appendChild(positionLabel);
    positionDiv.appendChild(positionInput);

    // Create elements for Type input
    const typeLabel = document.createElement('label');
    typeLabel.textContent = `Type${positionCount}:`;

    const typeInput = document.createElement('input');
    typeInput.type = 'text';
    typeInput.name = `type${positionCount}`;
    typeInput.placeholder = 'Enter Type';
    typeInput.required = true;

    positionDiv.appendChild(typeLabel);
    positionDiv.appendChild(typeInput);

    // Append the new fields to the form
    const positionFieldsContainer = document.getElementById('position-fields-container');
    positionFieldsContainer.appendChild(positionDiv);
  }

  function removePositionField() {
    const positionFieldsContainer = document.getElementById('position-fields-container');

    // Remove last added Position and Type fields
    const positionFields = positionFieldsContainer.getElementsByClassName('position-field');
    if (positionFields.length > 0) {
      positionFieldsContainer.removeChild(positionFields[positionFields.length - 1]);
      positionCount--;
    }
  }

  function generateJson() {
    reqCode = document.getElementById('device-name').value;
    const taskType = document.getElementById('task-type').value;
    const positionFields = document.querySelectorAll('.position-field');

    positionCodePath = [];

    positionFields.forEach((positionField, index) => {
      const positionCode = positionField.querySelector('input[name^="position"]').value;
      const type = positionField.querySelector('input[name^="type"]').value;
      positionCodePath.push({ positionCode, type });
    });

    const jsonObject = {
      reqCode,
      taskTyp: taskType,
      positionCodePath,
    };

    generatedJson = JSON.stringify(jsonObject, null, 2);

    document.getElementById('json-format').value = generatedJson;

  }

  function saveJson() {
    const buttonSelect = document.getElementById('button-select');
    const selectedButton = buttonSelect.value;
    websocket.send(`deviceName:${document.getElementById('device-name').value}`);
    websocket.send(`apiURL:${document.getElementById('apiURL').value}`);
    if (generatedJson) {
      alert(`Saved JSON for ${selectedButton}\n\n`);
      if (buttonSelect.value == "Button 1") {
        taskType1 = document.getElementById('task-type').value;
        positionCodePath1 = positionCodePath;

        var jsonObject1 = {
          reqCode: reqCode1,
          taskTyp: taskType1,
          positionCodePath: positionCodePath1,
        };
        jsonObject1 = `JSON1:${JSON.stringify(jsonObject1)}`;
        websocket.send(jsonObject1);
        console.log(jsonObject1);

      }
      else if (buttonSelect.value == "Button 2") {
        taskType2 = document.getElementById('task-type').value;
        positionCodePath2 = positionCodePath;

        var jsonObject2 = {
          reqCode: reqCode2,
          taskTyp: taskType2,
          positionCodePath: positionCodePath2,
        };
        jsonObject2 = `JSON2:${JSON.stringify(jsonObject2)}`
        websocket.send(jsonObject2);
        console.log(jsonObject2);
        
      }
    } else {
      alert("No JSON generated yet.");
    }
  }

  document.getElementById('addPosition').addEventListener('click', addPositionField);
  document.getElementById('removePosition').addEventListener('click', removePositionField);
  document.getElementById('generateJson').addEventListener('click', generateJson);
  document.getElementById('save').addEventListener('click', saveJson);

  document.getElementById('singleModeCheck').addEventListener('change', toggleFormElements);
  document.getElementById('systemModeCheck').addEventListener('change', toggleFormElements);

  document.getElementById('btn1NameSave').addEventListener('click', saveButton1Name);
  document.getElementById('btn2NameSave').addEventListener('click', saveButton2Name);
  toggleFormElements();

});

function toggleFormElements() {
  const singleModeCheckbox = document.getElementById('singleModeCheck');
  const systemModeCheckbox = document.getElementById('systemModeCheck');
  const singleModeContent = document.getElementById('singleModeContent');
  const systemModeContent = document.getElementById('systemModeContent');

  // Determine if either checkbox is checked
  const singleModeChecked = singleModeCheckbox.checked;
  temp_singleModeChecked = singleModeChecked;
  const systemModeChecked = systemModeCheckbox.checked;
  temp_systemModeChecked = systemModeChecked;

  if (singleModeChecked) {
    websocket.send("checksingleMode");
    websocket.send("unchecksystemMode");
  }
  else if(!singleModeChecked){
    websocket.send("unchecksingleMode");
  }
  
  if (systemModeChecked) {
    websocket.send("checksystemMode");
    websocket.send("unchecksingleMode");
  }
  else if(!systemModeChecked){
    websocket.send("unchecksystemMode");
  }

  // Toggle form elements based on checkbox states
  if (singleModeChecked) {
    singleModeContent.classList.add('active');
    systemModeContent.classList.remove('active');
    toggleElements(singleModeContent, true);
    toggleElements(systemModeContent, false);
  } else if (systemModeChecked) {
    systemModeContent.classList.add('active');
    singleModeContent.classList.remove('active');
    toggleElements(systemModeContent, true);
    toggleElements(singleModeContent, false);
  }
  else {
    toggleElements(singleModeContent, false);
    toggleElements(systemModeContent, false);
  }

}

function toggleElements(container, isEnabled) {
  const elements = container.querySelectorAll('input, button, textarea, select');
  elements.forEach(element => {
    if (element.type !== 'checkbox' && element.type !== 'radio') {
      element.disabled = !isEnabled;
    }
  });
}

