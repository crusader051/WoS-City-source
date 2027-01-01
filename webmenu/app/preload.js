const {contextBridge,ipcRenderer}=require('electron')
contextBridge.exposeInMainWorld('classicUI',{
 postMessage:m=>ipcRenderer.send('game',m),
 addEventListener:(name,cb)=>{if(name==='message')ipcRenderer.on('state',(_,data)=>cb({data}))}
})