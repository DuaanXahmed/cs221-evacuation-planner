temporary Readme

# CS221 Campus Evacuation Planner

Build: g++ -std=c++17 -Iinclude src/*.cpp -o planner
Cost rule: OPEN=d, CONGESTED=1.5d, HAZARDOUS=3d, BLOCKED=unusable
Priority: severity*1000 + people (earlier time wins tie)
Branches: sadaan-graph, duaan-avl-heap, ayesha-sort-reports
Rule: never push directly to main, use Pull Requests