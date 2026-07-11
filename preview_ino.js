const fs = require('fs');
const path = require('path');

const inoPath = path.join(__dirname, 'fullandfinal.ino');
const outputPath = path.join(__dirname, 'ino_preview.html');
const dummyOutputPath = path.join(__dirname, 'ino_preview_dummy.html');

console.log('Extracting HTML from fullandfinal.ino...');

try {
    if (!fs.existsSync(inoPath)) {
        throw new Error(`Could not find fullandfinal.ino at ${inoPath}`);
    }

    const content = fs.readFileSync(inoPath, 'utf8');
    
    // Regex to match C++ raw string literals R"rawliteral(...)rawliteral"
    const regex = /R"rawliteral\([\s\S]*?\)rawliteral"/g;
    let match;
    let combinedHTML = '';
    
    while ((match = regex.exec(content)) !== null) {
        let chunk = match[0];
        // Strip off the leading R"rawliteral( (13 chars) and trailing )rawliteral" (12 chars)
        chunk = chunk.substring(13, chunk.length - 12);
        combinedHTML += chunk;
    }
    
    if (combinedHTML.trim()) {
        // 1. Write the standard live preview
        fs.writeFileSync(outputPath, combinedHTML, 'utf8');
        console.log('\x1b[32m%s\x1b[0m', `✓ Successfully generated live preview: ${outputPath}`);

        // 2. Modify poll function for the dummy preview
        const dummyJs = `
// Overridden poll function with dummy data for screenshotting
function poll() {
    var d = {
        autoMode: true,
        occupied: true,
        powerNow: 115.0,
        totalWh: 4.82,
        uptime: 14205,
        cost: 5.0,
        vacantDelay: 30000,
        syncState: "idle",
        lastSyncSuccess: false,
        lastSyncAttempted: false,
        staConnected: false,
        internetAvailable: false,
        apps: [
            {idx: 0, active: true, name: "Light", pin: 26, watts: 40.0, state: true, onSeconds: 7200, currentW: 40.0, wh: 80.0},
            {idx: 1, active: true, name: "Fan", pin: 25, watts: 75.0, state: true, onSeconds: 6800, currentW: 75.0, wh: 141.7},
            {idx: 2, active: true, name: "Projector", pin: 12, watts: 150.0, state: false, onSeconds: 1200, currentW: 0.0, wh: 50.0}
        ],
        logs: [
            "18:45:12 - System booted - AP mode",
            "18:45:30 - Connected to Station WiFi",
            "18:46:00 - Sync: Success (0 clients)",
            "19:54:10 - Motion detected (PIR)",
            "19:54:10 - Room now occupied",
            "19:54:10 - Light turned ON",
            "19:54:11 - Fan turned ON",
            "19:58:30 - Sync: Success (0 clients)"
        ]
    };
    
    var occCard=document.getElementById('occCard');
    var occStatus=document.getElementById('occStatus');
    var occLabel=document.getElementById('occLabel');
    var occIcon=document.getElementById('occIcon');
    
    occLabel.innerText='Occupancy';
    occStatus.innerText='Present';
    occIcon.innerText='👤';
    occCard.className='si occ-present';
    
    document.getElementById('pw').innerText=d.powerNow.toFixed(0);
    document.getElementById('te').innerText=d.totalWh.toFixed(1);
    document.getElementById('up').innerText=fu(d.uptime);
    
    document.getElementById('mg').checked=d.autoMode;
    document.getElementById('ml').innerHTML='<span style="color:var(--cyan)">● AUTO</span>';
    
    buildAppList(d.apps, d.autoMode);
    buildPowerStats(d.apps, d.cost);
    
    // Explicit network indicators requested by user
    document.getElementById('staStatus').innerHTML='<span class="net-dot net-err"></span><span>WiFi: AP Only</span>';
    document.getElementById('inetStatus').innerHTML='<span class="net-dot net-err"></span><span>Internet: --</span>';
    document.getElementById('syncStatus').innerHTML='<span class="net-dot net-warn"></span><span>DB: Waiting</span>';
    
    var sysDot=document.getElementById('sysDot');
    var sysLabel=document.getElementById('sysLabel');
    sysDot.className='dot dot-on';
    sysLabel.innerText='Online (AP)';
    
    document.getElementById('pirDelayVal').innerText = '30s';
    document.getElementById('pirDelayCur').innerText = 'Delay: 30s';
    document.getElementById('pirState').innerText = '🟢 Motion';
    document.getElementById('pirOcc').innerText = 'Occupied';
    
    // Line chart mock data
    if (lb.length === 0) {
        lb = ["19:58:00", "19:58:05", "19:58:10", "19:58:15", "19:58:20", "19:58:25", "19:58:30"];
        pd = [115.0, 115.0, 40.0, 40.0, 0.0, 115.0, 115.0];
    }
    
    if(chartJsLoaded&&pc){
        updateChartDatasets(d.apps);
        var lineDs=pc.data.datasets[pc.data.datasets.length-1];
        lineDs.data = pd.slice();
        pc.data.labels = lb.slice();
        pc.update('none');
    }else{
        updateTextChart(d.apps,d.powerNow);
    }
    
    ga(d);
    
    if(d.logs&&d.logs.length){
        var lh='';d.logs.forEach(function(l){lh+='<div>'+l+'</div>';});
        document.getElementById('lg').innerHTML=lh;
    }
}

// Trigger mock data polling
setTimeout(poll, 100);
`;
        
        // Find the script end and inject the mock loop in place of fetch polling
        let dummyHTML = combinedHTML.replace(/function poll\(\)\{[\s\S]*?setInterval\(poll,2500\);\s*setTimeout\(poll,500\);/g, dummyJs);
        
        fs.writeFileSync(dummyOutputPath, dummyHTML, 'utf8');
        console.log('\x1b[32m%s\x1b[0m', `✓ Successfully generated dummy preview: ${dummyOutputPath}`);
        console.log('You can now open "ino_preview_dummy.html" to take screenshots!');
    } else {
        console.log('\x1b[31m%s\x1b[0m', '✗ No rawliteral HTML blocks were found in fullandfinal.ino.');
    }
} catch (err) {
    console.error('\x1b[31m%s\x1b[0m', `Error: ${err.message}`);
}

