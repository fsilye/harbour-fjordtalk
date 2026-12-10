// Copyright (c) 2026 Frank Paul Silye
// SPDX-License-Identifier: Apache-2.0

// Part of FingerprintCheckPage (a diagnostic, loaded with a Loader so a
// missing Sailfish.Secrets module only fails the Loader). Reports what
// Sailfish Secrets offers on this phone: its default plugins, the
// authentication plugins with their flags, and, when asked (tryPrompt),
// what happens when a secret with a lock of its own is stored with the
// system's default authentication: the system shows its own dialog then.
import QtQuick 2.0
import Sailfish.Secrets 1.0 as Secrets

Item {
    id: probe

    // The probe secret; stored standalone, so it is never in a collection.
    readonly property string probeName: "harbour-fjordtalk-fingerprint-probe"

    signal report(string line)

    // Called once the page listens to report.
    function start() {
        report("Sailfish.Secrets 1.0: loaded")
        describeManager()
        pluginInfo.startRequest()
    }

    function describeManager() {
        report("defaultAuthenticationPluginName: " + manager.defaultAuthenticationPluginName)
        report("inAppAuthenticationPluginName: " + manager.inAppAuthenticationPluginName)
        report("defaultStoragePluginName: " + manager.defaultStoragePluginName)
        report("defaultEncryptionPluginName: " + manager.defaultEncryptionPluginName)
        report("defaultEncryptedStoragePluginName: " + manager.defaultEncryptedStoragePluginName)
    }

    function resultText(result) {
        if (!result)
            return "no result"
        return "code " + result.code + ", error " + result.errorCode
                + (result.errorMessage ? " (" + result.errorMessage + ")" : "")
    }

    function describePlugins(kind, plugins) {
        report(kind + ": " + (plugins ? plugins.length : 0))
        for (var i = 0; plugins && i < plugins.length; ++i)
            report("  " + plugins[i].name + " | " + plugins[i].displayName
                   + " | v" + plugins[i].version + " | flags " + plugins[i].statusFlags)
    }

    function pluginsFinished() {
        report("PluginInfoRequest: " + resultText(pluginInfo.result))
        describePlugins("authenticationPlugins", pluginInfo.authenticationPlugins)
        describePlugins("storagePlugins", pluginInfo.storagePlugins)
        describePlugins("encryptionPlugins", pluginInfo.encryptionPlugins)
        describePlugins("encryptedStoragePlugins", pluginInfo.encryptedStoragePlugins)
    }

    function probeSecret() {
        var secret = manager.constructSecret()
        secret.name = probeName
        secret.collectionName = ""
        secret.storagePluginName = manager.defaultEncryptedStoragePluginName
        secret.type = "Blob"
        secret.data = manager.fromBase64("cHJvYmU=") // "probe"
        return secret
    }

    // StoreSecretRequest: 2 = StandaloneCustomLockSecret; 11 =
    // CustomLockAccessRelock; 0 = OwnerOnlyMode; 1 = SystemInteraction.
    function tryPrompt() {
        report("StoreSecretRequest with " + manager.defaultAuthenticationPluginName + " ...")
        storeRequest.secret = probeSecret()
        storeRequest.startRequest()
    }

    Secrets.SecretManager {
        id: manager
    }

    Secrets.PluginInfoRequest {
        id: pluginInfo

        manager: manager
        onStatusChanged: {
            if (status === Secrets.Request.Finished)
                probe.pluginsFinished()
        }
    }

    Secrets.StoreSecretRequest {
        id: storeRequest

        manager: manager
        secretStorageType: 2
        encryptionPluginName: manager.defaultEncryptionPluginName
        authenticationPluginName: manager.defaultAuthenticationPluginName
        customLockUnlockSemantic: 11
        accessControlMode: 0
        userInteractionMode: 1
        onStatusChanged: {
            if (status === Secrets.Request.Finished)
                probe.report("StoreSecretRequest: " + probe.resultText(result))
        }
    }

}
