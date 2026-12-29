Kristaps Štāls, ks23121

# AES app docker container

## Windows 10

### 1. Install Docker Desktop

Install Docker Desktop: https://docs.docker.com/desktop/setup/install/windows-install/

Make sure it is running.

### 2. Install and start VcXsrv

Install VcXsrv: https://sourceforge.net/projects/vcxsrv/

Start XLaunch with:
- Multiple windows
- Start no client
- Check Disable access control

### 3. Build the image

Open PowerShell in this project folder:

```powershell
docker build -t aes-app .
```

### 4. Run the application

```powershell
docker run --rm -e DISPLAY=host.docker.internal:0.0 aes-app
```

## Linux

### 1. Install Docker

Install Docker Engine (https://docs.docker.com/engine/install/) or Docker Desktop (https://docs.docker.com/desktop/setup/install/linux/).

Make sure the Docker service is running:

```bash
sudo systemctl start docker
```

### 2. Allow Docker to access your display

For an X11 session, run:

```bash
xhost +local:docker
```

### 3. Build the image

Open a terminal in the project folder:

```bash
docker build -t aes-app .
```

### 4. Run the application

```bash
docker run --rm \
    -e DISPLAY="$DISPLAY" \
    -v /tmp/.X11-unix:/tmp/.X11-unix \
    aes-app
```