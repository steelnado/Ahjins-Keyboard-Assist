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
  const tests=[[4,"hi how are u"],[4,"hi how are u\x01"],[2,"I finished the project yesterday. Can you send me the photos?"],[4,"I am tired and I want to go home"]];
  for(let field of ['msg','txt']){
    for(let [style,input,expected] of tests){
      await win.webContents.executeJavaScript('window.box=document.getElementById("'+field+'");box.value="";box.textContent="";box.focus();window.sent=[];box.onkeydown=e=>{if(e.key==="Enter"){e.preventDefault();sent.push(box.isContentEditable?box.textContent:box.value)}};true')
      await sleep(30)
      expected=run(win.getNativeWindowHandle(),input,style); if(expected===input)failed++;
      await sleep(160)
      let actual=await win.webContents.executeJavaScript('sent');
      if(actual.length!==1||actual[0].replaceAll('\u00a0',' ')!==expected)failed++;
      console.log(field,style,JSON.stringify(actual),JSON.stringify(expected))
    }
  }
  run(win.getNativeWindowHandle(),'',0)
  console.log('failed:',failed)
  clearTimeout(timeout);app.exit(failed?1:0)
}).catch(e=>{console.error(e);app.exit(2)})
