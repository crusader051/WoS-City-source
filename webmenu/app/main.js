'use strict'
const {app,BrowserWindow,ipcMain,session}=require('electron')
const net=require('net'),path=require('path'),os=require('os')
const arg=process.argv.find(a=>/^--classic-ui=(title|pause)-[a-f0-9]{32}$/.test(a))
if (!arg) process.exit(2)
const key=arg.slice(13), title=key.startsWith('title-')
app.setPath('userData',path.join(app.getPath('appData'),'WoSClassic',title?'title':'pause'))
app.commandLine.appendSwitch('disable-background-networking')
const pipe=net.createConnection('\\\\.\\pipe\\WoS-'+key)
let win,buffer=''
const quit=()=>app.exit(0)
pipe.on('error',quit).on('close',quit)
pipe.setEncoding('utf8').on('data',chunk=>{
 buffer+=chunk
 if(buffer.length>4194304)return quit()
 for(let i;(i=buffer.indexOf('\n'))>=0;){
  const line=buffer.slice(0,i);buffer=buffer.slice(i+1)
  if(line==='!quit')return quit()
  if(win&&!win.isDestroyed())try{win.webContents.send('state',JSON.parse(line))}catch{}
 }
})
app.whenReady().then(()=>{
 const s=session.defaultSession
 s.setPermissionRequestHandler((wc,p,cb)=>cb(false))
 s.webRequest.onBeforeRequest((d,cb)=>cb({cancel:! /^(file:|data:|blob:|about:)/.test(d.url)}))
 win=new BrowserWindow({show:false,frame:false,width:1280,height:720,backgroundColor:'#000000',webPreferences:{
   preload:path.join(__dirname,'preload.js'),sandbox:true,nodeIntegration:false,contextIsolation:true,backgroundThrottling:false,devTools:false}})
 win.removeMenu()
 win.webContents.setWindowOpenHandler(()=>({action:'deny'}))
 win.webContents.on('will-navigate',e=>e.preventDefault())
 win.webContents.on('render-process-gone',quit)
 win.on('closed',quit)
 ipcMain.on('game',(e,m)=>{
   if(e.sender!==win.webContents||e.senderFrame!==win.webContents.mainFrame||typeof m!=='string'||m.length>4095||/[\r\n\0]/.test(m))return
   pipe.write('M'+m+'\n')
 })
 pipe.write('H'+win.getNativeWindowHandle().readUInt32LE()+'\n')
 win.loadFile(path.resolve(__dirname,'../../../',title?'title/index.html':'index.html'),{hash:'map'}).catch(quit)
}).catch(quit)
