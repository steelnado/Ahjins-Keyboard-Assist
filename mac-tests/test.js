const {app,BrowserWindow}=require("electron"),run=require("./harness.node");
app.setPath('userData',__dirname+'/profile')
app.dock.hide()
const sleep=n=>new Promise(resolve=>setTimeout(resolve,n));
const timeout=setTimeout(()=>app.exit(3),15000)
app.whenReady().then(async()=>{
  const win=new BrowserWindow({width:500,height:250,show:false,webPreferences:{backgroundThrottling:false,spellcheck:false}})
  await win.loadURL('data:text/html,'+encodeURIComponent('<div id="msg" role="textbox" spellcheck="false" contenteditable="true" style="white-space:pre-wrap"></div><textarea id="txt"></textarea>'))
  win.webContents.focus(); await sleep(200)
  let failed=0;
  for(let compat of [false,true]) for(let field of ['msg','txt']){
    for(let [input,expected] of [['ik ix hllo ','idk idc hello '],['IK, IX! fr ngl.','IDK, IDC! fr ngl.'],['ik \b yo ','ik yo '],['lowky bsti noap rn idc idk ','lowkey bestie nocap rn idc idk ']]){
      await win.webContents.executeJavaScript('window.box=document.getElementById("'+field+'");box.value="";box.textContent="";box.focus();true')
      await sleep(60)
      let responder=run(win.getNativeWindowHandle(),input,compat);
      await sleep(150)
      let actual=await win.webContents.executeJavaScript('box.isContentEditable?box.textContent:box.value');
      if(actual.replaceAll('\u00a0',' ')!==expected)failed++;
      console.log(compat,field,responder,JSON.stringify(actual),JSON.stringify(expected))
    }
  }
  console.log('failed:',failed)
  clearTimeout(timeout);app.exit(failed?1:0)
}).catch(e=>{console.error(e);app.exit(2)})
