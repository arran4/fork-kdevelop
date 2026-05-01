Plan:
1.  **RefToolView Implementation**: Create `reftoolview.h` and `reftoolview.cpp` in `plugins/git`.
    - This view will display git branches (local and remote) and virtual refs like "HEAD".
    - Need to query `git branch -a` or similar to populate this view.
    - Implement a `RefToolViewFactory` similar to `CommitToolViewFactory`.
2.  **GitPlugin Changes**:
    - Add `m_refToolViewFactory` to `GitPlugin`.
    - Register it with `ICore::self()->uiController()->addToolView()`.
3.  **UI Capabilities**:
    - Allow switching branches.
    - If the git state is dirty, prompt the user to stash changes or automatically stash them.
4.  **CMake Changes**:
    - Add `reftoolview.cpp` to `plugins/git/CMakeLists.txt`.
5.  **Pre-commit steps**
    - Complete pre commit steps.
6.  **Submit**
