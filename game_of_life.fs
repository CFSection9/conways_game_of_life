#version 330

// Input vertex attributes (from vertex shader)
in vec2 fragTexCoord;
in vec4 fragColor;

// Input uniform values
uniform sampler2D texture0;
uniform vec2 resolution;

// Output fragment color
out vec4 finalColor;

void main()
{
    vec2 texelSize = 1.0 / resolution;
    vec2 uv = fragTexCoord;

    // Count live neighbors
    int neighbors = 0;

    // Check all 8 neighbors
    neighbors += int(texture(texture0, uv + vec2(-texelSize.x, -texelSize.y)).g > 0.5); // top-left
    neighbors += int(texture(texture0, uv + vec2(0.0, -texelSize.y)).g > 0.5);          // top
    neighbors += int(texture(texture0, uv + vec2(texelSize.x, -texelSize.y)).g > 0.5);  // top-right
    neighbors += int(texture(texture0, uv + vec2(-texelSize.x, 0.0)).g > 0.5);          // left
    neighbors += int(texture(texture0, uv + vec2(texelSize.x, 0.0)).g > 0.5);           // right
    neighbors += int(texture(texture0, uv + vec2(-texelSize.x, texelSize.y)).g > 0.5);  // bottom-left
    neighbors += int(texture(texture0, uv + vec2(0.0, texelSize.y)).g > 0.5);           // bottom
    neighbors += int(texture(texture0, uv + vec2(texelSize.x, texelSize.y)).g > 0.5);   // bottom-right

    // Get current cell state (green channel > 0.5 means alive)
    bool alive = texture(texture0, uv).g > 0.5;

    // Apply Conway's Game of Life rules
    bool nextState = false;
    if (alive) {
        // Cell survives if it has 2 or 3 neighbors
        nextState = (neighbors == 2 || neighbors == 3);
    } else {
        // Cell is born if it has exactly 3 neighbors
        nextState = (neighbors == 3);
    }

    // Output: Green for alive, Black for dead
    if (nextState) {
        finalColor = vec4(0.0, 1.0, 0.0, 1.0); // Green = alive
    } else {
        finalColor = vec4(0.0, 0.0, 0.0, 1.0); // Black = dead
    }
}
