const fs = require('fs');
const path = require('path');

const inoPath = path.join(__dirname, 'fullandfinal.ino');
const outputPath = path.join(__dirname, 'ino_preview.html');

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
        fs.writeFileSync(outputPath, combinedHTML, 'utf8');
        console.log('\x1b[32m%s\x1b[0m', `✓ Successfully generated: ${outputPath}`);
        console.log('You can now open "ino_preview.html" in your web browser to check the layout!');
    } else {
        console.log('\x1b[31m%s\x1b[0m', '✗ No rawliteral HTML blocks were found in fullandfinal.ino.');
    }
} catch (err) {
    console.error('\x1b[31m%s\x1b[0m', `Error: ${err.message}`);
}
