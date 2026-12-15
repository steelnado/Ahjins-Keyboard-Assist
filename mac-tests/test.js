const {app,BrowserWindow}=require("electron"),run=require("./harness.node");
app.setPath('userData',__dirname+'/profile')
app.dock.hide()
const sleep=n=>new Promise(resolve=>setTimeout(resolve,n));
const timeout=setTimeout(()=>app.exit(3),60000)
app.whenReady().then(async()=>{
  const win=new BrowserWindow({width:500,height:250,show:false,webPreferences:{backgroundThrottling:false,spellcheck:false}})
  await win.loadURL('data:text/html,'+encodeURIComponent('<div id="msg" role="textbox" spellcheck="false" contenteditable="true" style="white-space:pre-wrap"></div><textarea id="txt"></textarea>'))
  win.webContents.focus();await sleep(180)
  let failed=0;
  const tests=[
    "Hail! How farest thou?",
    "Good day. How are you today?",
    "Hello! How have you been?",
    "Good morrow! How dost thou fare?",
    "Hey! How's it going?",
    "Hi. How are you?",
    "Ahoy! How be ye?",
    "Hello! How is everything going on your end?",
    "Greetings! How have things been on your side?",
    "Greetings! How have you been of late?",
    "Hi! How are things?",
    "Hello! How are things going?",
    "Hey there! How have things been with you?",
    "Hey! How's life treating you?",
    "Hey! How's everything going with you?",
    "yo! how u been?",
    "Good day to you! How do you find yourself this day?",
    "Well met! How dost thou fare at court?",
    "Well met, traveller! How fares thy journey?",
    "Greetings, wanderer! How fares thy spirit?",
    "Greetings, dear friend! How fares thy heart today?",
    "Hey, stranger! How's life been treating you?",
    "Greetings, human! What is your current status?",
    "Come in, crew! How are things on your end of the link?",
    "Good day! What's the latest with you?",
    "Hey, team! How are you holding up?",
    "Hi there! How are you feeling today?",
    "Good day! How have things been on your end?",
    "Greetings, noble guest! How dost thou fare?",
    "Hey there! How's it going?"
].map((v,i)=>[i+1,"hi how are u",v])
  tests.push([3,'can u help me today','Could you please help me today?'],[2,'hey can you send me the file tomorrow? thanks','Good day. Would you be able to send me the file tomorrow? Thank you.'])
  tests.push([2,"I can't join because I have to work. Can we play tomorrow?","Given that I need to work, I am unable to join. Shall we play tomorrow?"],
      [4,"I went to the park and saw a dog","Upon reaching the park, I beheld a dog."],
      [2,"hi how are u? I finished the project yesterday. I think we should review the notes. Can u help me today?","Good day. How are you today? Yesterday, I completed the project. My view is that we should review the notes. Would you be able to assist me today?"],
      [2,"hi how are u\x01","Good day. How are you today?"])
  for(let field of ['msg','txt']){
    for(let [style,input,expected] of tests){
      await win.webContents.executeJavaScript('window.box=document.getElementById("'+field+'");box.value="";box.textContent="";box.focus();window.sent=[];box.onkeydown=e=>{if(e.key==="Enter"){e.preventDefault();sent.push(box.isContentEditable?box.textContent:box.value)}};true')
      await sleep(30)
      run(win.getNativeWindowHandle(),input,style);
      await sleep(160)
      let actual=await win.webContents.executeJavaScript('sent');
      if(actual.length!==1||actual[0].replaceAll('\u00a0',' ')!==expected)failed++;
      console.log(field,style,JSON.stringify(actual),JSON.stringify(expected))
    }
  }
  console.log('failed:',failed)
  clearTimeout(timeout);app.exit(failed?1:0)
}).catch(e=>{console.error(e);app.exit(2)})
