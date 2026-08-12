# Handover guide

This document describes some tips to apply before handing over the project to the next group.

## General

- Document everything which is broken or incomplete; otherwise the next team will lose time debugging and they will have a bad start
- Document troubleshooting tips for common issues you encountered, so the next group can build on your knowledge and doesn't have to spend the time investigating it themselves
- Remove obsolete files from the project, they might only confuse the next group; if necessary they can still recover these files from the Git history
- Remember that the next group only has this Git repository as starting point and their team members might have different areas of expertise, so document everything they need for an initial development setup
- If your final presentation PDF file is not too large, push it to the Git repository, as well as any tips you have for future groups
- Perform a complete test run for the [starting instructions](./Starting%20the%20project.md) to make sure they are complete and don't leave anything unclear

## h-da cloud

If you used the h-da cloud and it contains data which the next group will need, either commit it to Git (but not large files such as video recordings), or contact the professor. Otherwise this data might get lost.

## GitLab

Remember that the next group will have a new GitLab repository and cannot access your GitLab data such as issues or pull requests.

- Go through open issues and check if they have actually been resolved or if they contain important information or actions to perform which are needed for the next group
- Go through open merge requests and check if they should be merged

## Git

- Verify that all changes from the lab PC and the Raspberry Pis have been pushed to GitLab
- Go through unmerged branches and see if the changes should be merged
- Finally after your last changes add a Git tag, matching the existing ones, such as `group-10-final` (or alternatively tell the next group to do that as their first action)
