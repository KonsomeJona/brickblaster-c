/* Both child frames are from this package's origin, on TakoHi and itch. */
const game=document.getElementById('game'),editor=document.getElementById('editor');
const origin=location.origin;
let selected=null,ready=false;
const waiters=[];
editor.src='editor/index.html'+location.search+location.hash;
function say(text){document.getElementById('game-status').textContent=text;}
function gameReady(){
 ready=true;document.getElementById('original').disabled=false;
 say('Jeu original prêt. Cliquez dans le jeu pour commencer.');
 waiters.splice(0).forEach(resolve=>resolve());
}
async function load(bytes,metadata){
 if(!ready)await new Promise((resolve,reject)=>{const timer=setTimeout(()=>reject(Error('Le chargement du jeu prend trop de temps. Réessayez.')),55000);waiters.push(()=>{clearTimeout(timer);resolve();});});
 const count=game.contentWindow.BrickGame.load(bytes,metadata);
 selected={title:String(metadata.title||'Création'),count,bank:bytes.length===31200};
 document.getElementById('original-game').scrollIntoView({block:'start',behavior:'instant'});
 game.contentWindow.BrickGame.activate();update();
}
function update(){
 if(!selected||!ready)return;
 const api=game.contentWindow.BrickGame;
 if(!api.state(3)){selected=null;say('Jeu original — choisissez votre partie dans le menu.');return;}
 const mode=api.state(0),number=api.state(1);
 say(selected.title+' — '+(mode===11?'Terminé !':selected.bank?'Monde : niveau '+Math.min(number,selected.count)+' / '+selected.count:'Niveau seul')+(mode===2?' · Espace pour lancer':''));
}
window.addEventListener('message',async event=>{
 if(event.origin!==origin)return;
 const data=event.data;
 if(event.source===game.contentWindow && data?.type==='brick-game-ready'){gameReady();return;}
 if(event.source!==editor.contentWindow)return;
 if(data?.type==='brick-editor-height'){
  if(Number.isFinite(data.height))editor.style.height=Math.max(600,Math.min(16000,Math.ceil(data.height)+12))+'px';return;
 }
 if(data?.type!=='brick-play')return;
 try{await load(data.bytes,data.metadata||{});editor.contentWindow.postMessage({type:'brick-game-result',request:data.request},origin);}
 catch(error){editor.contentWindow.postMessage({type:'brick-game-result',request:data.request,error:error.message},origin);say(error.message);}
});
game.addEventListener('load',()=>{if(game.contentWindow.Module?.gameReady&&!ready)gameReady();});
document.getElementById('original').onclick=()=>{game.contentWindow.BrickGame.original();selected=null;say('Jeu original — choisissez votre partie dans le menu.');};
document.getElementById('library-link').onclick=event=>{event.preventDefault();editor.contentDocument?.getElementById('library')?.scrollIntoView({block:'start',behavior:'smooth'});};
setInterval(update,250);
// The marketing page embeds this whole stack, with one outer scrollbar.
new ResizeObserver(()=>{if(parent!==window)parent.postMessage({type:'brick-page-height',height:document.querySelector('main').getBoundingClientRect().height},origin);}).observe(document.querySelector('main'));
