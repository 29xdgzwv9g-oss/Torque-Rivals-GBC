// The page at /admin, for removing entries. The password stays in the open tab only.
export default `<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><title>Torque Rivals scores</title>
<meta name="viewport" content="width=device-width,initial-scale=1"><meta name="robots" content="noindex">
<style>
body{margin:0 auto;max-width:760px;padding:24px 16px;background:#0e222d;color:#a5c8d1;font:17px/1.5 system-ui,sans-serif}
h1,h2{color:#4fc5d5;line-height:1.1}input,button{font:inherit;min-height:44px;padding:0 12px;border-radius:6px}
input{background:#0a1922;color:#fff;border:2px solid #355c71}button{background:none;color:#a5c8d1;border:2px solid #355c71;cursor:pointer}
button.sure{background:#c89b44;border-color:#c89b44;color:#0e222d}table{width:100%;border-collapse:collapse}td{padding:6px 8px 6px 0;border-top:1px solid #244558}
td:last-child{text-align:right}form{display:flex;gap:8px;flex-wrap:wrap}
</style></head><body><h1>Torque Rivals scores</h1>
<form id="f"><input id="p" type="password" placeholder="Admin password" autocomplete="current-password" required><button>Show scores</button></form>
<p id="m" role="status"></p><div id="b"></div>
<script>
const $=i=>document.getElementById(i);
const T=["Harbor Loop","Container Maze","Lantern Alley","Red Gate Run","Arcology Ring","Glass Highway","Sludge Works","Rust Spiral","Zero Point"];
const title=b=>["Fastest season","Most dares won","Most damage","Most Cred"][b]||T[(b-4)%9]+(b>12?", reversed":"");
const value=r=>r.board===0?Math.floor(r.value/600)+":"+((r.value%600)/10).toFixed(1).padStart(4,"0"):r.board>3?(Math.floor(r.value/6)/10).toFixed(1):r.value;
const add=(to,tag,text)=>{const e=document.createElement(tag);if(text!=null)e.textContent=text;to.append(e);return e};
async function ask(path,method){
  $("m").textContent="";
  const r=await fetch("/admin/scores"+path,{method,headers:{Authorization:"Bearer "+$("p").value}}).catch(()=>null);
  const d=r?await r.json():{error:"No connection."};
  if(!r||!r.ok){$("m").textContent=d.error;return}
  $("b").replaceChildren();let last=-1,t;
  if(!d.boards.length)$("m").textContent="No scores yet.";
  for(const s of d.boards){
    if(s.board!==last){add($("b"),"h2",title(s.board));t=add($("b"),"table");last=s.board}
    const row=add(t,"tr");add(row,"td",s.name);add(row,"td",value(s));add(row,"td",s.at.slice(0,10));
    const cell=add(row,"td");
    for(const [label,end] of [["Remove",""],["Remove all from this player","/all"]]){
      const b=add(cell,"button",label);cell.append(" ");
      b.onclick=()=>{if(b.className)ask("/"+s.id+end,"DELETE");else{b.className="sure";b.textContent="Sure?"}};
    }
  }
}
$("f").onsubmit=e=>{e.preventDefault();ask("","GET")};
</script></body></html>`;
