# Lab setup

Describes how the lab room in the university is set up and which parts the project consists of.

This document is mainly intended to provide a better understanding about the project structure and to provide help in case parts of the project have to be set up again (e.g. due to hardware faults).

## Hardware setup

### Billiard table

_see also the [project history](./project-history/) for more additional information; especially the documentation from the first groups_

- 3 projectors below the billiard table, using mirrors to project onto the playing area
- Raspberry Pi for LEDs, see the [Pi setup documentation](/src/Hardware/README.md) for more information
- LEDs in border of billiard table to show Player trun
- Kinect v2 above billiard table

### PC

- Projectors of billiard table connected via HDMI (some with adapters) to PC  
Note: If you want to access the boot menu of the PC, pay attention which port the monitor is using, otherwise the boot menu might be shown on one of the projectors (even if turned off); the current setup properly shows the boot menu on the monitor.
- NVIDIA graphics card
- WiFi adapter at front USB port
- Kinect and Raspberry Pi connected to front USB ports
- SSD (current Windows installation) and HDD (old unused Windows installation), see [software section below](#pc-software) for more details

## PC software

Note: Group 10 reinstalled Windows 10 on the SSD of the PC because the performance of the previous installation on the HDD was bad and it was running out of disk space (respectively had unfavorable disk partitioning). Don't touch the old Windows installation on the HDD (partitions `D:` and `F:`) for now, unless you really need that space.

- Installed software:
  - Download latest NVIDIA graphics drivers; perform clean install discarding existing profiles
  - Visual Studio Code
  - Git for Windows
  - PowerShell 7
  - Windows Terminal (from Microsoft Store)
  - Kinect for Windows Runtime 2.0
  - Optional: Kinect for Windows SDK, to use tools such as Kinect Studio for recording and replaying, see also <https://kinect.github.io/tutorial/lab11/index.html>
  - PyCharm  
    For Git setup when PyCharm asks for Git authentication, choose the credential manager as option
  - IntelliJ IDEA
- Install driver for WiFi adapter  
  Unfortunately there does not seem to be an official driver download site. We download the driver version 9.2.0.19 from <https://www.atherosdrivers.com/atheros-wireless-drivers-AR9271-windows7-64bit.html> (SHA-256 checksum: `3f4e12f9b3233e900daf71bf695e94deff24bf079d6966babb08aeb4012c8a8e`).
- For the WiFi adapter (Atheros AR9271): Open the Device Manager, expand the "Network adapters" section, select the WiFi adapter, open Properties and under "Power Management" disable "Allow the computer to turn off this device to save power".
- [Set up NVIDIA Surround](#nvidia-surround-setup)
- [Set up Git repository access](#access-to-git-repository)
- [Set up h-da cloud access](#h-da-cloud)

### NVIDIA Surround setup

NVIDIA Surround is used to make Windows treat the 3 separate projectors as a single display. This simplifies showing fullscreen windows on them.

Note that setting up NVIDIA Surround can be quite annoying and frustrating because during the setup the NVIDIA Control Panel often hangs for short times, and sometimes even freezes or crashes. The following steps should hopefully describe how to set up NVIDIA Surround from scratch, but some steps might be missing or might be incomplete.

[Nvidia Surround Guide](NvidiaSurround/NVIDIA_Surround_Setup_Guide.md)

### Access to Git repository

To allow the lab PC to access the Git repository without having to provide your student credentials, you can use a [GitLab project access token](https://code.fbi.h-da.de/help/user/project/settings/project_access_tokens). When using this access token for authentication, you can specify an arbitrary username and provide the access token as password, see details below.

1. Create a project access token on the GitLab repository settings page and copy it to clipboard or temporarily to a text editor.
    - If you only want to allow read access from the lab PC use role "Reporter" and `read_repository` scope
    - If you want to allow write access (i.e. push commits from the lab PC) use role "Developer" and scopes `read_repository` and `write_repository`. The "Developer" role does not permit to push onto protected branches such as `main`, so you need to push to separate branches. You could instead give the token the "Maintainer" role, but that might give it too much permissions.
2. Create a new directory on the lab PC
3. In that directory
    ```
    git init
    git config credential.helper manager
    ```
4. Edit `.git/config` in that directory, add the following (adjust the Git repository URL and username for your group):
    ```
    [credential "https://code.fbi.h-da.de/mmbt/ss2023/multimediabillardtable-10.git"]
    	username = billiard-10
    ```
    This makes sure the credentials are requested for that project, regardless of any other credentials for different projects / users set on the PC. The username here is arbitrary, but you should choose a meaningful, group-specific name because it will appear in the Windows Credential Manager.
5. Set the remote repository (adjust the Git repository URL for your group)
    ```
    git remote add origin https://code.fbi.h-da.de/mmbt/ss2023/multimediabillardtable-10.git
    ```
6. Clone the repository, as usual  
Git should ask for a password for the username specified in step 4; provide the GitLab project access token from step 1 as password.

Alternatively you can use a [Deploy token](https://docs.gitlab.com/user/project/deploy_tokens/) to achieve the same

### h-da cloud

To share recordings and other large files you need for testing in your group, you can use the h-da cloud. Ask the professor to create a folder with write access for you, he will then provide you a link to the cloud folder. Clarify with him that the expiration of the link is after the end of the semester.

Prefer the h-da cloud over Git because otherwise all of your team members have to clone these large files, even if they don't need them. Also, due to how Git works, once these large files are reachable from `main` they will always be part of the Git history and be cloned by default, even if you delete them in a later commit again. There are advanced Git feature to avoid cloning the complete project or to rewrite the Git history but they are cumbersome and potentially destructive. So ideally avoid committing large files to the Git repository in the first place.
