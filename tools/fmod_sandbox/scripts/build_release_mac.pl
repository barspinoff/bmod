#!/usr/bin/perl

use strict;
use warnings;
use Cwd;

my $fileHandleIn;
my $result;
my $profile_all;

my $CLIENTROOT               = cwd . "/../../..";
my $SANDBOXPATH              = "$CLIENTROOT/tools/fmod_sandbox/mac";
my $FMOD_H_FILENAME          = "$CLIENTROOT/src/fmod.h";
my $BUILD_LOG_FILENAME       = "$CLIENTROOT/tools/fmod_sandbox/scripts/.build_log";
my $TEMPBUILDDIR             = "/tmp/fmod_build_temp/FMOD Sandbox";
my $INSTALLER_FILENAME       = "fmod_sandbox-installer.pmdoc";

my $release_name;
my $release_installer_name;
my $major_version;
my $minor_version;
my $dev_version;



#
# Start build for Mac
#
print "Building Sandbox Mac\n";
system("rm -f '$BUILD_LOG_FILENAME'");
$profile_all = time;



#
# Sync to head revision
#
print "Syncing to head revision...\n";
system("p4 -u build -c Cyrax -p 192.168.1.100:1666 sync");
print "Sync complete.\n";



#
# Get the version number from fmod.h
#
print "Getting version number...\n";
open($fileHandleIn, "< $FMOD_H_FILENAME") or die "Can't open $FMOD_H_FILENAME: $!\n";
while (<$fileHandleIn>)
{
    if (/#define\s+FMOD_VERSION\s+0x\d\d\d(\d)(\d\d)(\d\d)/)
    {
        $major_version = $1;
        $minor_version = $2;
        $dev_version   = $3;
        last;
    }
}
close($fileHandleIn);

$release_name = "fmodsandbox" . $major_version . $minor_version . $dev_version . "mac";
$release_installer_name = $release_name . "-installer";
print "Release Name: $release_name\n";



#
# Build everything
#
print "Build All...\n";

chdir "$SANDBOXPATH";
print "Cleaning FMOD Sandbox...";
$result = system("xcodebuild -project fmod_sandbox.xcodeproj -target fmod_sandbox clean >> '$BUILD_LOG_FILENAME'");
if ($result != 0)
{
    print "\nERROR: Couldn't clean FMOD Sandbox!\n";
    exit 1;
}
print "Done.\n";

print "Building FMOD Sandbox...";
$result = system("xcodebuild -project fmod_sandbox.xcodeproj -target fmod_sandbox -configuration Release >> '$BUILD_LOG_FILENAME'");
if ($result != 0)
{
    print "\nERROR: Couldn't build FMOD Sandbox!\n";
    exit 1;
}
print "Done.\n";



#
# Create, populate and clean the distribution directory
#
print "Creating distribution directory...\n";
system("rm -Rf '$TEMPBUILDDIR'");
system("mkdir -p '$TEMPBUILDDIR'");

# Copy in the app (media is in app)
chdir "$SANDBOXPATH";
system("cp -Rf 'version/fmod_sandbox.app' '$TEMPBUILDDIR'");

# Copy in documentation
system("mkdir -p '$TEMPBUILDDIR/documentation'");
system("cp -f '../documentation/FMOD_Sandbox.pdf' '$TEMPBUILDDIR/documentation/fmod_sandbox.pdf'");

# Remove .DS_Store files
system("find '$TEMPBUILDDIR' -iname '*.DS_Store' -exec rm -f {} \\;");
# Remove dummy.txt files
system("find '$TEMPBUILDDIR' -iname 'dummy.txt' -exec rm -f {} \\;");



#
# Make installer package
#
print "Making the installer and release image...\n";
chdir "$SANDBOXPATH";

# Create the package on the desktop
system("mkdir -p ~/'Desktop/Release/$release_installer_name'");
system("rm -Rf ~/'Desktop/Release/$release_installer_name/FMOD_Sandbox.pkg'");
system("PackageMaker --doc '$INSTALLER_FILENAME' --out ~/'Desktop/Release/$release_installer_name/FMOD_Sandbox.pkg' --title 'FMOD Sandbox v$major_version.$minor_version.$dev_version' --version $major_version.$minor_version.$dev_version --id org.fmod.fmod_sandbox.pkg");

# Create an image of the package
system("rm -f ~/'Desktop/Release/$release_installer_name.dmg'");
system("hdiutil create -layout SPUD -srcfolder ~/'Desktop/Release/$release_installer_name' ~/'Desktop/Release/$release_installer_name.dmg'");

# Cleanup
system("rm -Rf ~/'Desktop/Release/$release_installer_name/'");



print "\n";
print "==========================================================================\n";
print "Build complete\n";
print "==========================================================================\n";

$profile_all = time - $profile_all;

printf("Total time    %02d:%02d\n\n", $profile_all / 60, $profile_all % 60);
